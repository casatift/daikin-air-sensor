#!/usr/bin/env python3
"""Windows-native BLE (BLUFi) scanner & Wi-Fi/gateway provisioner for Daikin G3 (BRY88BBA15G).

Uses `bleak` directly with Windows Bluetooth (no Linux/BlueZ required).
"""
import argparse
import asyncio
import ipaddress
from bleak import BleakClient, BleakScanner

TX_UUID = '0000ff01-0000-1000-8000-00805f9b34fb'
RX_UUID = '0000ff02-0000-1000-8000-00805f9b34fb'


async def scan_g3(timeout: float = 10.0):
    print(f'Scanning BLE for SENSOR3_* ({timeout}s)...', flush=True)
    devices = await BleakScanner.discover(timeout=timeout)
    found = []
    for d in devices:
        name = (d.name or '').strip()
        if name.upper().startswith('SENSOR3_'):
            found.append((name, d.address))
            print(f'  FOUND: name={name}  ble_address={d.address}', flush=True)
    if not found:
        print('  No SENSOR3_* device found. Short-press the G3 back network button and retry.', flush=True)
    return found


async def provision_g3(ble_address: str | None, device_name: str | None,
                       ssid: str, password: str, gateway_ip: str, gateway_mac: str):
    if not ble_address:
        found = await scan_g3(10.0)
        if not found:
            raise SystemExit(1)
        if len(found) > 1 and not device_name:
            raise SystemExit('Multiple SENSOR3_* devices found; pass --address or --name')
        if device_name:
            matches = [x for x in found if x[0].upper() == device_name.upper()]
            if not matches:
                raise SystemExit(f'Device {device_name} not found')
            device_name, ble_address = matches[0]
        else:
            device_name, ble_address = found[0]

    mac = bytes.fromhex(gateway_mac.replace(':', '').replace('-', ''))
    if len(mac) != 6 or mac[0] & 1 or mac == bytes(6):
        raise ValueError('Invalid virtual gateway MAC')
    ssid_b = ssid.encode('utf-8')
    pass_b = password.encode('utf-8')
    gw_b = str(ipaddress.IPv4Address(gateway_ip)).encode('ascii')
    if not 1 <= len(ssid_b) <= 32 or len(pass_b) > 64:
        raise ValueError('Invalid Wi-Fi field length')

    body = (
        bytes([0x42, 1, 0, 0, len(ssid_b)]) + ssid_b
        + bytes([len(pass_b)]) + pass_b
        + bytes([len(gw_b)]) + gw_b
        + bytes([6]) + mac + bytes([3])
    )

    blufi_ready = asyncio.Event()
    ver_info = []

    def on_notify(_sender, data: bytearray):
        if len(data) >= 6 and data[0] == 0x41:
            ver_info.append((data[4], data[5]))
            blufi_ready.set()

    print(f'Connecting to {device_name or ""} ({ble_address})...', flush=True)
    async with BleakClient(ble_address, timeout=25.0) as client:
        await client.start_notify(RX_UUID, on_notify)
        seq = 0

        async def send(kind: int, payload: bytes = b'', control: int = 0):
            nonlocal seq
            frame = bytes([kind, control, seq, len(payload)]) + payload
            await client.write_gatt_char(TX_UUID, frame, response=True)
            seq = (seq + 1) & 255

        await send(0x1C)
        await asyncio.wait_for(blufi_ready.wait(), timeout=6.0)
        print(f'BLUFi version: {ver_info[0][0]}.{ver_info[0][1]}', flush=True)

        fragments = 0
        rem = body
        while len(rem) > 16:
            await send(0x4D, len(rem).to_bytes(2, 'little') + rem[:14], 0x10)
            rem = rem[14:]
            fragments += 1
            await asyncio.sleep(0.5)
        await send(0x4D, rem, 0x00)
        fragments += 1
        print(f'Sent Wi-Fi + virtual gateway ({gateway_ip}) config in {fragments} fragments!', flush=True)
        await asyncio.sleep(2.0)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest='cmd', required=True)
    s = sub.add_parser('scan')
    s.add_argument('--timeout', type=float, default=10.0)
    pr = sub.add_parser('provision')
    pr.add_argument('--address', help='BLE address (auto-discovers if omitted)')
    pr.add_argument('--name', help='Expected SENSOR3_xxxxxx name')
    pr.add_argument('--ssid', required=True)
    pr.add_argument('--password', required=True)
    pr.add_argument('--gateway-ip', default='192.168.137.1')
    pr.add_argument('--gateway-mac', default='020000000001')
    a = p.parse_args()
    if a.cmd == 'scan':
        asyncio.run(scan_g3(a.timeout))
    else:
        asyncio.run(provision_g3(a.address, a.name, a.ssid, a.password, a.gateway_ip, a.gateway_mac))


if __name__ == '__main__':
    main()
