# 大金三代彩屏空气传感器（BRY88BBA15G）· ESPHome + 米家 3 Pro 双模固件（v2）

本目录提供大金第三代彩屏空气质量检测仪（**`BRY88BBA15G`**）的自研开源固件与 **Windows 本机免拆原厂 OTA 工具**（免 Docker、免 Linux、免改主路由器）。

> **重要提醒**：**严禁把二代（`BRY88AB151K` / `BRY88AA151K`）固件刷入三代，也严禁把本目录三代固件刷入二代！** 二代与三代硬件架构完全不同：三代所有传感器均挂在原厂屏幕主控 **`SWM34S`** 上，ESP32 仅通过板内 UART1（`TX=GPIO16`, `RX=GPIO17`, `115200 8N1`）与屏幕主控通信。

---

## 功能特性（v2，已实机验证）

- **保留原厂彩屏 MCU（`SWM34S`）与自由 OTA 权**：只替换 ESP32 应用，不刷社区带签名锁固件，自带 `captive_portal`（`DAIKIN-G3 Fallback Hotspot`）、Web 后台与开放 ESPHome OTA。
- **全量传感器接入 Home Assistant**：直接读取原厂 `SWM34S` 已完成热补偿与饱和水汽压重算的读数：
  - 温度（SHT3x）、湿度（SHT3x）、CO₂（CM1106）、PM2.5（AM1008L）、TVOC（AM1008L，预热完成后出 ppb）
- **米家 3 Pro 双模并发**：伪装为 **米家智能温湿度计 3 Pro（`MJWSD07MMC`）**，支持手机蓝牙直连及米家蓝牙网关加密广播，Web/HA 内置 `Mi Home Re-pair` 重配按钮。
- **彩屏对时与室外天气（含室外 PM2.5）**：
  - ESPHome SNTP 自动同步时间到彩屏；
  - 提供 `esphome.daikin_g3_sensor_set_weather` 动作与 Web 控件，可由 Home Assistant 推送**室外温度、室外湿度、室外 PM2.5 与 8 类原厂天气图标**（零 ESP32 TLS 内存占用）。
- **彩屏控制与原厂校准**：
  - **Screen Brightness**（`0–100%` 实时调亮度）
  - **Do Not Disturb**（夜间免打扰开关 + 起止时间 `HH:MM`，同时提供 `esphome.daikin_g3_sensor_set_dnd` 动作）
  - **CO2 Calibration (400ppm)** / **TVOC Calibration**（原厂校准命令，需满足预热时长与通风/洁净环境条件）

---

## 预编译 OTA 固件

| 文件 | 大小 | SHA-256 | 说明 |
| --- | --- | --- | --- |
| [firmware/ota/daikin-g3-t3pro-v2.ota.bin](../firmware/ota/daikin-g3-t3pro-v2.ota.bin) | `1,253,840` 字节 (`1.196 MiB`) | `dd12f7e3fc50a92a2f38660dfcdf1b55bb3a219e9865d4089ec4de98b28db587` | BRY88BBA15G v2 双模 OTA 应用镜像（满足原厂单槽 ≤ `1,966,080` 字节 / `1.875 MiB` 限制） |

---

## Windows 本机免拆原厂 OTA 首刷步骤（免 Docker / 免改路由器）

> **前提条件**：原厂 ESP32 须为支持动态下载根证书的版本（实测验证于 `V01.02.00` / 2024 年 10 月及以后构建）。早期 2023 年构建若不支持 `/gateway/getCaCertificateInfo`，需拆机走串口刷写。
>
> **本机依赖**：Windows 10/11（带蓝牙与 2.4GHz 移动热点）、Python 3，安装两个纯 Python 包：`pip install bleak cryptography`。

### 1. 开启 Windows 2.4 GHz 移动热点并临时接管 DNS

1. 打开 **设置 → 网络和 Internet → 移动热点**，频段选 **2.4 GHz**，开启开关（默认热点网关为 `192.168.137.1`），记下热点名称和密码。
2. 用 **管理员 PowerShell** 添加 3 条临时 `hosts` 解析并放行 443 / 8883 端口：

```powershell
Add-Content -Path C:\Windows\System32\drivers\etc\hosts -Value "`n192.168.137.1 newlifemulti.daikin-china.com.cn # daikin-g3-tmp`n192.168.137.1 newlifemulti-cdh.daikin-china.com.cn # daikin-g3-tmp`n192.168.137.1 newlifemulti-cdh-core.daikin-china.com.cn # daikin-g3-tmp"
ipconfig /flushdns
New-NetFirewallRule -DisplayName "DaikinG3-OTA-Temp" -Direction Inbound -Protocol TCP -LocalPort 443,8883 -Action Allow
```

### 2. 只读探测（确认设备支持免拆）

在 `daikin-g3/tools/` 目录启动只读探测服务（不推送任何固件）：

```powershell
py -3 .\g3_server.py --address 192.168.137.1 --work-dir .\lab
```

给 G3 通电并**短按一次背面网络键**（不要长按），另开终端通过 Windows 蓝牙下发移动热点与虚拟网关配置：

```powershell
py -3 .\g3_ble_provision.py provision --ssid "<你的Windows热点名>" --password "<你的热点密码>" --gateway-ip 192.168.137.1
```

若探测服务日志出现：
- `DEVICE REQUESTED DYNAMIC ROOT CA (/gateway/getCaCertificateInfo) -> STOCK OTA SUPPORTED!`
- `[MQTT] SNAPSHOT physics={"machine_name": "BRY88BBA15G", ...}`

即确认该机支持免拆 OTA。

### 3. 免拆刷入 v2 双模固件

按 `Ctrl+C` 停止只读服务，以 `--enable-update` 模式重新启动（复用同一个 `.\lab` 证书目录）：

```powershell
py -3 .\g3_server.py --address 192.168.137.1 --work-dir .\lab --enable-update --firmware ..\..\firmware\ota\daikin-g3-t3pro-v2.ota.bin --version V99.00.00
```

等待设备自动重连 8883、接收触发并下载完整镜像（日志出现 `GET /firmware/bry88-esp32-app.bin -> 200 (artifact, 1253840B)`），传输期间**切勿断电**。完成后设备自动重启进入新固件。

### 4. 清理临时环境并配网

1. 关闭 Windows 移动热点，在 **管理员 PowerShell** 中清理临时 `hosts` 与防火墙规则：

```powershell
(Get-Content C:\Windows\System32\drivers\etc\hosts) | Where-Object { $_ -notmatch '# daikin-g3-tmp' } | Set-Content C:\Windows\System32\drivers\etc\hosts
ipconfig /flushdns
Remove-NetFirewallRule -DisplayName "DaikinG3-OTA-Temp" -ErrorAction SilentlyContinue
```

2. 连接开放热点 **`DAIKIN-G3 Fallback Hotspot`**，打开 **`http://192.168.4.1/`** 配置家庭 2.4GHz Wi-Fi。
3. 连入局域网后，即可在 Home Assistant 的 ESPHome 集成中自动发现 `daikin-g3-sensor`，并可在米家 App 中搜索添加 **`MJWSD07MMC`**。

---

## Home Assistant 彩屏天气同步自动化示例

将 `weather.home`（和可选的 `sensor.outdoor_pm25`）替换为你 HA 中的实际实体即可：

```yaml
alias: 大金G3彩屏天气自动同步
mode: restart
triggers:
  - trigger: state
    entity_id:
      - weather.home
      - sensor.outdoor_pm25
  - trigger: time_pattern
    minutes: "/15"
  - trigger: homeassistant
    event: start
conditions:
  - condition: not
    conditions:
      - condition: state
        entity_id: weather.home
        state:
          - unavailable
          - unknown
actions:
  - action: esphome.daikin_g3_sensor_set_weather
    data:
      temperature: "{{ state_attr('weather.home', 'temperature') | float(-100) | round(0) | int }}"
      humidity: "{{ state_attr('weather.home', 'humidity') | float(200) | round(0) | int }}"
      pm25: "{{ states('sensor.outdoor_pm25') | int(-100) }}"
      weather_code: >-
        {% set s = states('weather.home') %}
        {% set map = {
          'sunny': 1, 'clear-night': 1,
          'partlycloudy': 2,
          'cloudy': 3,
          'rainy': 4, 'pouring': 4, 'lightning': 4, 'lightning-rainy': 4,
          'snowy': 5, 'snowy-rainy': 5, 'hail': 5,
          'fog': 6,
          'haze': 7, 'exceptional': 7,
          'windy': 8, 'windy-variant': 8
        } %}
        {{ map.get(s, 0) }}
```

---

## 自行编译

在 `daikin-g3/esphome/` 目录下使用 **ESPHome 2026.11.0** 编译：

```sh
esphome compile daikin-g3.yaml
```

后续升级直接通过设备 Web 后台 OTA Update 或 `esphome upload daikin-g3.yaml --device <设备IP>` 无线完成。

---

## 参考与致谢

- G3 原厂屏幕串口协议与免拆迁移原理参考：[phicomm-io/iotcloud-community-firmware](https://github.com/phicomm-io/iotcloud-community-firmware)
- 米家 3 Pro BLE 协议栈参考：[haohaozi328-arch/miot-ble-sdk](https://github.com/haohaozi328-arch/miot-ble-sdk)
