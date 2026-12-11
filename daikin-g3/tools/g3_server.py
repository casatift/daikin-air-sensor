#!/usr/bin/env python3
"""Windows-native Daikin G3 (BRY88BBA15G) local stock OTA probe & custom-firmware server.

Runs in a single Python 3 process (no Docker, no Mosquitto, no OpenSSL CLI):
  - Generates self-signed CA:TRUE cert/key via `cryptography`
  - Serves stock HTTPS endpoints on TCP 443
  - Serves minimal TLS MQTT 3.1.1 broker + local gateway responder on TCP 8883
  - Defaults to PROBE-ONLY mode (never offers firmware unless --enable-update --firmware is passed)
  - Accepts ANY valid raw ESP32 OTA app image (0xE9, chip_id=0, <= 0x1E0000 bytes)
"""
import argparse
import asyncio
import datetime
import hashlib
import ipaddress
import json
import re
import secrets
import ssl
import struct
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID

BASE = '/ota/tenant/VRV/device/'
HOST = 'newlifemulti.daikin-china.com.cn'
HOSTS = [
    'newlifemulti.daikin-china.com.cn',
    'newlifemulti-cdh.daikin-china.com.cn',
    'newlifemulti-cdh-core.daikin-china.com.cn',
]
ARTIFACT = '/firmware/bry88-esp32-app.bin'
MAX_APP = 0x1E0000  # 1,966,080 bytes (1.875 MiB)


def normalize_device(value: str) -> str:
    value = value.replace(':', '').replace('-', '').upper()
    if not re.fullmatch(r'[0-9A-F]{12}', value):
        raise ValueError('device must be a 12-hex-digit MAC')
    return value


def stock_password(device: str) -> str:
    crc = 0
    for i, byte in enumerate(bytes.fromhex(device)):
        crc ^= (byte + 10 * (i + 1)) & 255
        for _ in range(8):
            if crc & 1:
                crc ^= 0x10811
            crc >>= 1
        crc &= 65535
    return f'{crc:04X}'


def load_custom_app(path: Path) -> bytes:
    raw = path.read_bytes()
    if not 32 <= len(raw) <= MAX_APP:
        raise ValueError(f'app must be 32..{MAX_APP} bytes (got {len(raw)}); whole-flash images are rejected')
    if raw[0] != 0xE9 or not 1 <= raw[1] <= 16 or raw[12:14] != b'\0\0':
        raise ValueError('expected an ESP32 raw OTA app header (magic 0xE9, ESP32 chip ID 0)')
    return raw


def ensure_cert(cert_path: Path, key_path: Path, address: str) -> None:
    if cert_path.exists() and key_path.exists():
        return
    ip_obj = ipaddress.ip_address(address)
    cert_path.parent.mkdir(parents=True, exist_ok=True)
    key_path.parent.mkdir(parents=True, exist_ok=True)
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    subject = issuer = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, HOST)])
    now = datetime.datetime.now(datetime.timezone.utc)
    san_list = [x509.DNSName(h) for h in HOSTS] + [x509.IPAddress(ip_obj)]
    cert = (
        x509.CertificateBuilder()
        .subject_name(subject)
        .issuer_name(issuer)
        .public_key(key.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(now - datetime.timedelta(days=1))
        .not_valid_after(now + datetime.timedelta(days=30))
        .add_extension(x509.BasicConstraints(ca=True, path_length=None), critical=True)
        .add_extension(
            x509.KeyUsage(
                digital_signature=True,
                content_commitment=False,
                key_encipherment=True,
                data_encipherment=False,
                key_agreement=False,
                key_cert_sign=True,
                crl_sign=True,
                encipher_only=False,
                decipher_only=False,
            ),
            critical=True,
        )
        .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), critical=False)
        .add_extension(x509.SubjectAlternativeName(san_list), critical=False)
        .sign(key, hashes.SHA256())
    )
    cert_path.write_bytes(cert.public_bytes(serialization.Encoding.PEM))
    key_path.write_bytes(
        key.private_bytes(
            serialization.Encoding.PEM,
            serialization.PrivateFormat.TraditionalOpenSSL,
            serialization.NoEncryption(),
        )
    )
    print(f'[CERT] Created CA:TRUE certificate for {address} -> {cert_path}', flush=True)


# ---------------------- HTTPS 443 Server ----------------------
def make_https_handler(device_box, origin, app, version, broker_ca):
    token = secrets.token_urlsafe(24)
    md5 = hashlib.md5(app).hexdigest() if app is not None else None

    class Handler(BaseHTTPRequestHandler):
        protocol_version = 'HTTP/1.0'
        server_version = 'daikin-g3-local/1'
        timeout = 15

        def log_message(self, *_):
            pass

        def setup(self):
            super().setup()
            self.connection.settimeout(self.timeout)

        def reply(self, status, payload, event, binary=False):
            body = payload if binary else json.dumps(payload, separators=(',', ':')).encode()
            self.send_response(status)
            self.send_header('Content-Type', 'application/octet-stream' if binary else 'application/json')
            self.send_header('Content-Length', str(len(body)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            if self.command != 'HEAD':
                if binary and event == 'artifact':
                    self.connection.settimeout(120)
                    print(f'[HTTPS] artifact-start bytes={len(body)}', flush=True)
                    for offset in range(0, len(body), 2048):
                        self.wfile.write(body[offset:offset + 2048])
                else:
                    self.wfile.write(body)
            print(f'[HTTPS] {self.command} {self.path.split("?")[0]} -> {status} ({event}, {len(body)}B)', flush=True)

        def deny(self, status=403):
            self.reply(status, {'errcode': 1, 'data': {}}, 'rejected')

        def check_device(self, dev_id: str) -> str | None:
            try:
                norm = normalize_device(dev_id)
            except ValueError:
                return None
            if device_box['device'] is None:
                device_box['device'] = norm
                print(f'[HTTPS] Auto-detected device STA MAC: {norm}', flush=True)
            if norm != device_box['device']:
                return None
            return norm

        def do_GET(self):
            url = urlsplit(self.path)
            if url.path == '/mqtt/root-ca.pem' and broker_ca is not None:
                return self.reply(200, broker_ca, 'broker-ca', binary=True)
            if url.path == BASE + 'deviceLogin':
                query = parse_qs(url.query)
                identity = query.get('deviceId', [''])[0]
                password = query.get('pwd', [''])[0]
                dev = self.check_device(identity)
                if not dev or not secrets.compare_digest(password, stock_password(dev)):
                    return self.deny()
                return self.reply(200, {'errcode': 0, 'data': {'token': token}}, 'login')
            if url.path == ARTIFACT and app is not None:
                if self.headers.get('Range'):
                    return self.deny(416)
                return self.reply(200, app, 'artifact', binary=True)
            self.deny(404)

        def do_HEAD(self):
            if urlsplit(self.path).path == ARTIFACT and app is not None:
                return self.reply(200, app, 'artifact-head', binary=True)
            self.deny(404)

        def do_POST(self):
            path = urlsplit(self.path).path
            broker_path = path in ('/jwt/getToken', '/gateway/getCaCertificateInfo')
            if path != BASE + 'checkUpgrade-json' and not (broker_path and broker_ca is not None):
                return self.deny(404)
            if not broker_path and not secrets.compare_digest(self.headers.get('token', ''), token):
                return self.deny()
            try:
                size = int(self.headers.get('Content-Length', '0'))
                if not 0 < size <= 4096:
                    return self.deny(413)
                request = json.loads(self.rfile.read(size))
                if not isinstance(request, dict):
                    return self.deny(400)
                if broker_path:
                    cid = str(request.get('clientId', ''))
                    raw_dev = cid[7:] if (path == '/jwt/getToken' and cid.startswith('SENSOR:')) else cid
                    dev = self.check_device(raw_dev)
                    if not dev or not secrets.compare_digest(str(request.get('password', '')), stock_password(dev)):
                        return self.deny()
                    if path == '/jwt/getToken':
                        return self.reply(200, {'errcode': 0, 'data': token}, 'broker-login')
                    if request.get('clientType') != 'SENSOR' or request.get('domainType') != 'DEVICE_EMQ':
                        return self.deny()
                    print('[HTTPS] *** DEVICE REQUESTED DYNAMIC ROOT CA (/gateway/getCaCertificateInfo) -> STOCK OTA SUPPORTED! ***', flush=True)
                    return self.reply(200, {'errcode': 0, 'data': {'downloadInfo': {
                        'resourcesPath': origin + '/mqtt/root-ca.pem',
                        'md5': hashlib.md5(broker_ca).hexdigest()}}}, 'broker-ca-info')
                dev = self.check_device(str(request.get('deviceId', '')))
                if not dev:
                    return self.deny()
                current = request.get('firmwareVersion')
                dtype = request.get('deviceType')
                print(f'[HTTPS] checkUpgrade-json deviceType={dtype} current={current}', flush=True)
                if not isinstance(current, str) or not 0 < len(current) <= 128:
                    return self.deny(400)
            except (ValueError, UnicodeError):
                return self.deny(400)
            offer = app is not None and dtype == 'SENSOR3_ESP32' and current != version
            data = {'haveNewVersion': int(offer)}
            if offer:
                data['firmware'] = {'version': version, 's3Url': origin + ARTIFACT, 'md5': md5}
            self.reply(200, {'errcode': 0, 'data': data}, 'offer' if offer else 'no-update')

    return Handler


class QuietHTTPSServer(ThreadingHTTPServer):
    daemon_threads = True

    def handle_error(self, request, client_address):
        print(f'[HTTPS] connection error from {client_address[0]}', flush=True)


# ---------------------- Minimal TLS MQTT 3.1.1 Broker ----------------------
def encode_varint(n: int) -> bytes:
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        if n:
            b |= 0x80
        out.append(b)
        if not n:
            break
    return bytes(out)


def build_mqtt_publish(topic: str, payload: bytes, qos: int = 0, pkt_id: int = 1) -> bytes:
    tb = topic.encode('utf-8')
    body = struct.pack('!H', len(tb)) + tb
    if qos == 1:
        body += struct.pack('!H', pkt_id)
    body += payload
    hdr = 0x30 | (qos << 1)
    return bytes([hdr]) + encode_varint(len(body)) + body


async def read_mqtt_packet(reader: asyncio.StreamReader):
    first = await reader.readexactly(1)
    b0 = first[0]
    mult = 1
    rem = 0
    while True:
        b = (await reader.readexactly(1))[0]
        rem += (b & 0x7F) * mult
        if not (b & 0x80):
            break
        mult *= 128
        if mult > 128 * 128 * 128:
            raise ValueError('malformed remaining length')
    payload = await reader.readexactly(rem) if rem else b''
    return b0, payload


async def handle_mqtt_client(reader: asyncio.StreamReader, writer: asyncio.StreamWriter,
                             device_box: dict, gateway: str, trigger_version: str | None):
    peer = writer.get_extra_info('peername')
    client_id = None
    triggered = False
    pkt_counter = 1
    print(f'[MQTT] TLS connection accepted from {peer}', flush=True)
    try:
        while True:
            b0, body = await read_mqtt_packet(reader)
            ptype = b0 >> 4
            if ptype == 1:  # CONNECT
                proto_len = struct.unpack('!H', body[0:2])[0]
                pos = 2 + proto_len + 4  # proto_name + level + flags + keepalive
                cid_len = struct.unpack('!H', body[pos:pos + 2])[0]
                client_id = body[pos + 2:pos + 2 + cid_len].decode('utf-8', 'replace')
                if client_id.startswith('SENSOR:') and len(client_id) == 19:
                    if device_box['device'] is None:
                        device_box['device'] = client_id[7:].upper()
                print(f'[MQTT] *** New client connected as {client_id} ***', flush=True)
                writer.write(b'\x20\x02\x00\x00')  # CONNACK OK
                await writer.drain()
            elif ptype == 8:  # SUBSCRIBE
                pid = struct.unpack('!H', body[0:2])[0]
                pos = 2
                grants = bytearray()
                topics = []
                while pos < len(body):
                    tlen = struct.unpack('!H', body[pos:pos + 2])[0]
                    t = body[pos + 2:pos + 2 + tlen].decode('utf-8', 'replace')
                    qos = body[pos + 2 + tlen]
                    topics.append(t)
                    grants.append(min(qos, 1))
                    pos += 3 + tlen
                print(f'[MQTT] SUBSCRIBE {topics}', flush=True)
                writer.write(b'\x90' + encode_varint(2 + len(grants)) + struct.pack('!H', pid) + bytes(grants))
                await writer.drain()
            elif ptype == 12:  # PINGREQ
                writer.write(b'\xD0\x00')
                await writer.drain()
            elif ptype == 14:  # DISCONNECT
                print(f'[MQTT] Client {client_id} disconnected cleanly', flush=True)
                break
            elif ptype == 3:  # PUBLISH
                qos = (b0 >> 1) & 3
                tlen = struct.unpack('!H', body[0:2])[0]
                topic = body[2:2 + tlen].decode('utf-8', 'replace')
                pos = 2 + tlen
                if qos > 0:
                    pid = struct.unpack('!H', body[pos:pos + 2])[0]
                    pos += 2
                    writer.write(b'\x40\x02' + struct.pack('!H', pid))  # PUBACK
                    await writer.drain()
                msg = body[pos:]
                print(f'[MQTT] PUBLISH {topic} ({len(msg)}B)', flush=True)
                dev = device_box['device']
                if not dev:
                    continue
                root = f'SENSOR/{dev}'
                gw = gateway.upper()
                gw_root = f'IPBOX/{gw}/{root}/mqtt'
                routes = {
                    f'{root}/mqtt/event/upload_snapshot': f'{root}/mqtt/event_response/snapshot_upload',
                    f'{root}/mqtt/event/get_weather': f'{root}/mqtt/event_response/get_weather',
                    f'{root}/IPBOX/{gw}/mqtt/event/login_ipbox': f'{root}/IPBOX/{gw}/mqtt/event_response/login_ipbox',
                    f'{gw_root}/service/get_filter_sensor3': f'{gw_root}/service_response/get_filter_sensor3',
                    f'{gw_root}/service/get_error_sensor3': f'{gw_root}/service_response/get_error_sensor3',
                }
                if topic in routes:
                    try:
                        req = json.loads(msg.decode('utf-8'))
                        tok = req.get('client_token', '')
                        if topic.endswith('upload_snapshot'):
                            phys = req.get('data', {}).get('physics', {})
                            print(f'[MQTT] SNAPSHOT physics={json.dumps(phys, ensure_ascii=False)}', flush=True)
                        resp_data = {}
                        if topic.endswith('/get_weather'):
                            resp_data = {'temperature': -100, 'humidity': 200, 'pm25': -100, 'weatherCode': 1}
                        elif topic.endswith('/get_filter_sensor3'):
                            resp_data = {'filter_infos': []}
                        elif topic.endswith('/get_error_sensor3'):
                            resp_data = {'error_infos': []}
                        reply_body = json.dumps(
                            {'code': 0, 'data': resp_data, 'client_token': tok, 'timestamp': int(time.time() * 1000)},
                            separators=(',', ':'),
                        ).encode('utf-8')
                        await asyncio.sleep(1.5)
                        writer.write(build_mqtt_publish(routes[topic], reply_body, qos=0))
                        await writer.drain()
                        print(f'[MQTT] compat-ack -> {routes[topic]}', flush=True)
                        if trigger_version and not triggered and topic.endswith('upload_snapshot'):
                            triggered = True
                            await asyncio.sleep(2.0)
                            ota_topic = f'{root}/mqtt/service/ota'
                            ota_payload = json.dumps({
                                'client_token': 'custom-' + secrets.token_hex(8),
                                'data': {
                                    'upgrade_method': 1,
                                    'upgrade_info': [{'device_type': 'SENSOR3_ESP32', 'to_version': trigger_version}],
                                },
                            }, separators=(',', ':')).encode('utf-8')
                            pkt_counter += 1
                            writer.write(build_mqtt_publish(ota_topic, ota_payload, qos=1, pkt_id=pkt_counter))
                            await writer.drain()
                            print(f'[MQTT] *** SENT ESP32 OTA TRIGGER -> {ota_topic} (to_version={trigger_version}) ***', flush=True)
                    except Exception as exc:
                        print(f'[MQTT] JSON/ack error: {exc}', flush=True)
    except (asyncio.IncompleteReadError, ConnectionResetError, ssl.SSLError, OSError) as exc:
        print(f'[MQTT] Connection closed ({peer}): {exc}', flush=True)
    finally:
        writer.close()


async def run_mqtt(bind: str, cert_path: Path, key_path: Path, device_box: dict,
                   gateway: str, trigger_version: str | None):
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(str(cert_path), str(key_path))
    srv = await asyncio.start_server(
        lambda r, w: handle_mqtt_client(r, w, device_box, gateway, trigger_version),
        host=bind,
        port=8883,
        ssl=ctx,
    )
    print(f'[MQTT] Listening on {bind}:8883 (TLS)', flush=True)
    async with srv:
        await srv.serve_forever()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--address', default='192.168.137.1', help='Host IP reachable by G3 (default: 192.168.137.1)')
    p.add_argument('--bind', default='0.0.0.0', help='Bind address (default: 0.0.0.0)')
    p.add_argument('--device', help='Optional 12-hex STA MAC (auto-detected if omitted)')
    p.add_argument('--gateway', default='020000000001', help='Virtual gateway MAC')
    p.add_argument('--work-dir', type=Path, default=Path('./lab'))
    p.add_argument('--enable-update', action='store_true', help='Serve --firmware and auto-trigger ESP32 OTA')
    p.add_argument('--firmware', type=Path, help='Custom ESP32 raw .ota.bin (<= 1.875 MiB)')
    p.add_argument('--version', default='V99.00.00', help='Target stock OTA version label')
    args = p.parse_args()

    device_box = {'device': normalize_device(args.device) if args.device else None}
    cert_path = args.work_dir / 'ca.pem'
    key_path = args.work_dir / 'ca.key'
    ensure_cert(cert_path, key_path, args.address)

    app = None
    trigger_ver = None
    if args.enable_update:
        if not args.firmware:
            p.error('--enable-update requires --firmware')
        app = load_custom_app(args.firmware)
        trigger_ver = args.version
        print(f'[MODE] OFFER-UPDATE: {args.firmware} ({len(app)}B, sha256={hashlib.sha256(app).hexdigest()})', flush=True)
    else:
        print('[MODE] PROBE-ONLY (no firmware will be offered or triggered)', flush=True)

    broker_ca = cert_path.read_bytes()
    origin = f'https://{args.address}'
    https_ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    https_ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    https_ctx.load_cert_chain(str(cert_path), str(key_path))
    https_srv = QuietHTTPSServer(
        (args.bind, 443),
        make_https_handler(device_box, origin, app, trigger_ver, broker_ca),
    )
    https_srv.socket = https_ctx.wrap_socket(https_srv.socket, server_side=True)
    t = threading.Thread(target=https_srv.serve_forever, daemon=True)
    t.start()
    print(f'[HTTPS] Listening on {args.bind}:443 (TLS, origin={origin})', flush=True)

    try:
        asyncio.run(run_mqtt(args.bind, cert_path, key_path, device_box, args.gateway, trigger_ver))
    except KeyboardInterrupt:
        pass
    finally:
        https_srv.shutdown()
        https_srv.server_close()


if __name__ == '__main__':
    main()
