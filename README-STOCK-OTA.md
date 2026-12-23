# 大金 BRY88AB151K 原厂免拆无线 OTA 刷机指南（AI 自动执行版）

## 适用范围与已知兼容性提示

- **已运行 ESPHome、设备网页可访问**：未装甲醛模块的 `BRY88AB151K` 可直接通过设备网页的 **OTA Update** 上传 **v19.2 米家温湿度计 3 Pro 双模版**（默认推荐）或 **树色 SS006 双模测试版**（可选），无需走原厂热点流程。[固件说明](miot-t3pro/esphome/README.md)
- **仍运行大金原厂固件（默认刷 v19.2，可选树色 SS006 测试版）**：支持将本页面链接直接贴给具备终端能力的 AI 自动完成无线免拆刷机。**刷机前需知悉以下批次兼容性差异**：
  - **已实测成功案例**：已实测 **3 台**未装甲醛模块的 `BRY88AB151K` 原厂机通过原厂免拆 OTA 首刷 v19.1 / v19.2 均正常重启并放出 `DAIKIN Fallback Hotspot` 完成配网，各平台也已有大量用户反馈刷机成功。
  - **树色 SS006 测试版提示**：树色版从原厂固件首刷的兼容性及米家配对、网关刷新仍待更多实机验证，建议追求稳妥的用户优先选默认的 v19.2。[树色测试版说明](miot-t3pro/esphome/README.md#树色-ss006-双模测试版)
  - **极少数已知失败案例**：目前仅 1 位用户反馈一台未装甲醛模块的 `BRY88AB151K`（ESP32-D0WDQ6 rev 1.0、4 MB Flash，原厂二级引导 `ESP-IDF v3.3-beta3-187-g97e7c14f4-dirty`）在原厂 OTA 返回 `OK` 后，从 `0x190000` 加载 v19.1 / v19.2 时发生 `RTCWDT_RTC_RESET` 循环复位（原因在于原厂 OTA 保留旧版二级引导和分区表）。[上游 Issue #26](https://github.com/louliangsheng/daikin-air-sensor/issues/26)
  - 如遇刷完返回 `OK` 但 2 分钟后无热点或循环复位，可直接按文末[串口恢复](#串口恢复)步骤刷入 `factory.bin`（同步更新二级引导与分区表）救回。

---

## 原厂免拆 OTA 自动执行流程（默认 v19.2，可选树色 SS006）

当用户提供本指南要求刷机时：先确认设备状态（已装 ESPHome 的设备走网页 OTA）。对原厂设备，AI 直接执行 **Phase 0** 完成发送脚本及默认固件（或用户已提前指定的固件）下载与校验，并在 **Phase 1** 引导用户确认型号、原厂固件、老引导风险以及**选择要刷入的固件版本（默认 v19.2 / 可选树色 SS006）**；用户确认并回复后，若选择了不同于 Phase 0 已下载的固件，**必须在切 Wi-Fi 前（仍联网时）先完成对应镜像的下载与 `--check-only` 校验**，再自动执行 **Phase 2 至 Phase 5**。

### 可选双模固件与连接参数（BRY88AB151K 无甲醛模块版）

| 选项 | 固件文件 / 直链 | 大小 | SHA-256 | 项目版本与米家显示 |
| --- | --- | --- | --- | --- |
| **① 默认推荐：v19.2 米家温湿度计 3 Pro 双模版** | `firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin`（[直链](https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin)） | `1,249,344` 字节（1.191 MiB） | `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214` | `T3PRO-v19.2-en` · 米家显示「米家智能温湿度计 3 Pro（`MJWSD07MMC`）」（温湿度/CO₂）；HA 显示全量温湿度/CO₂/PM2.5/TVOC |
| **② 可选测试：树色 SS006 双模测试版（v1.0.0）** | `firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin`（[直链](https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin)） | `1,251,040` 字节（1.193 MiB） | `ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c` | `SS006-v1.0.0-en` · 米家显示「树色空气检测仪（BLE）」（温湿度/CO₂/PM2.5 换算 AQI/TVOC，甲醛固定 0.00）；HA 显示全量浓度值；*原厂首刷及网关刷新待实机验证* |

两个镜像均满足原厂单槽 ≤ `1,572,864` 字节（1.5 MiB）限制，且均自动识别 PM2005 / PM2105。

| 通用连接参数 | 值 |
| --- | --- |
| OTA 发送器脚本 | `https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py` |
| 原厂 OTA 热点 | `daikin!` 开头（密码 `12345678`，网关与 OTA 服务 `192.168.4.1:8555`） |
| 刷机后新热点 | `DAIKIN Fallback Hotspot`（无密码开放热点，配网页面 `http://192.168.4.1/`） |

### 开始前的检查

1. 确认设备为未装甲醛模块的 **`BRY88AB151K`** 且正在运行大金原厂固件。已运行 ESPHome 的设备使用网页 OTA。
2. 原厂 OTA 使用 `firmware/ota/` 中的应用镜像（`0xE9` 文件头，大小 ≤ 1.5 MiB）。合并镜像 `firmware/daikin-air-t3pro-v19.2-en.factory.bin`（或旧版 `firmware/daikin-air-sensor-factory.bin`）用于下文的串口恢复，切勿用于原厂无线 OTA。
3. **先联网下文件、再切热点**：必须先在电脑联网状态下完成脚本与固件下载及 `--check-only` 校验，再引导用户操作设备并切换 Wi-Fi。
4. **不要删除用户原有的任何 Wi-Fi 配置**：添加临时 Wi-Fi Profile 时设置手动连接（`connectionMode=manual`），不改动用户常用网络。
5. **不要写死原厂版本标签**：上传前必须先执行 `--probe-versions` 探测高于当前原厂版本的首个接受标签。
6. **严禁使用 `curl` / HTTP 协议上传固件**：必须使用 `daikin_stock_ota.py`，刷写和重启期间提醒用户保持供电、切勿断电。

---

## Phase 0：自动准备与离线校验（电脑联网时执行）

AI 自动完成以下动作（无需询问用户，除非缺少 Python 3 或下载失败）：

1. 识别本机操作系统（Windows / macOS / Linux）、Python 3 命令（Windows 优先 `py -3`，其次 `python`；macOS/Linux 用 `python3`）及无线网卡状态（记录当前已连接的日常 Wi-Fi 名称，便于全部完成后提示用户切回）。
2. 建立工作目录（如 `./daikin-ota-work/`，若当前目录已是本仓库则可直接复用 `firmware/ota/` 下对应文件），下载配套发送器。若用户未提前指定固件版本，先预下载并校验默认的 **v19.2 米家温湿度计 3 Pro 双模版**；若用户在 Phase 1 改选**树色 SS006 双模测试版**，必须在切 Wi-Fi 前（仍联网时）补充下载并校验树色版镜像。

   **Windows PowerShell：**
   ```powershell
   New-Item -ItemType Directory -Force -Path .\daikin-ota-work | Out-Null
   Invoke-WebRequest -Uri "https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py" -OutFile ".\daikin-ota-work\daikin_stock_ota.py"
   # ① 默认推荐：v19.2 米家温湿度计 3 Pro 双模版
   Invoke-WebRequest -Uri "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin" -OutFile ".\daikin-ota-work\daikin-air-t3pro-v19.2-en.ota.bin"
   # ② 若用户选树色 SS006 测试版，改下此文件（需在切 Wi-Fi 前完成）
   # Invoke-WebRequest -Uri "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin" -OutFile ".\daikin-ota-work\daikin-air-shuse-v1.0.0-en.ota.bin"
   ```

   **macOS / Linux：**
   ```sh
   mkdir -p ./daikin-ota-work
   curl -fsSL "https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py" -o "./daikin-ota-work/daikin_stock_ota.py"
   # ① 默认推荐：v19.2 米家温湿度计 3 Pro 双模版
   curl -fsSL "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin" -o "./daikin-ota-work/daikin-air-t3pro-v19.2-en.ota.bin"
   # ② 若用户选树色 SS006 测试版，改下此文件（需在切 Wi-Fi 前完成）
   # curl -fsSL "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin" -o "./daikin-ota-work/daikin-air-shuse-v1.0.0-en.ota.bin"
   ```

3. 执行离线完整性校验（不连接设备）：

   **Windows PowerShell：**
   ```powershell
   # ① 默认 v19.2
   py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-t3pro-v19.2-en.ota.bin --sha256 a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214 --check-only
   # ② 可选 树色 SS006 测试版
   # py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-shuse-v1.0.0-en.ota.bin --sha256 ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c --check-only
   ```

   **macOS / Linux：**
   ```sh
   # ① 默认 v19.2
   python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-t3pro-v19.2-en.ota.bin --sha256 a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214 --check-only
   # ② 可选 树色 SS006 测试版
   # python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-shuse-v1.0.0-en.ota.bin --sha256 ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c --check-only
   ```

4. 确认输出匹配所选固件后，立即进入 **Phase 1**：
   - 默认 v19.2：`Image: 1249344 bytes; SHA256 a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214`
   - 树色 SS006 测试版：`Image: 1251040 bytes; SHA256 ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c`

---

## Phase 1：引导用户确认型号、选择固件版本并戳 RESET 进入原厂 OTA（此处必须暂停等待用户回复）

AI 向用户发送简洁清晰的确认、版本选择与操作提示，然后**停止工具调用，等待用户明确确认机型、选定固件版本并回复「准备好了」**（若用户反馈不是 `BRY88AB151K` 或当前不是原厂固件，AI 必须立即停止本流程并给出对应指引）：

> 发送脚本和默认的 **v19.2 双模固件**已下载并校验通过。刷机前请先确认以下信息并选择固件版本：
> 1. **确认设备型号为 `BRY88AB151K` 且未安装甲醛模块**（该型号右上角有甲醛扩展侧盖）。
> 2. **确认当前为大金原厂固件**且设备正常通电运行（已刷 ESPHome 的设备直接通过网页 `OTA Update` 升级，无需走此流程）。
> 3. **选择要刷入的双模固件版本（二选一）**：
>    - **① 默认推荐：v19.2 米家温湿度计 3 Pro 双模版**（`T3PRO-v19.2-en`）——已实测 3 台原厂机免拆首刷成功；米家显示温湿度/CO₂，Home Assistant 显示全量温湿度/CO₂/PM2.5/TVOC。
>    - **② 可选测试：树色 SS006 双模测试版**（`SS006-v1.0.0-en`）——米家识别为「树色空气检测仪（BLE）」，可额外在米家显示 PM2.5 换算的 AQI 和 TVOC（甲醛占位固定 0.00），HA 仍显示全量浓度值；*原厂首刷兼容性及米家配对/网关刷新仍待实机验证*。
> 4. **已知风险提示**：原厂免拆 OTA 不会替换设备原有的二级引导程序。目前已实测 3 台原厂机免拆首刷 v19.1/v19.2 正常启动，各平台也有大量刷机成功反馈，目前仅 1 人提交 Issue 反馈老版原厂引导（`ESP-IDF v3.3-beta3`）刷后循环复位；如遇刷完无热点，需拆机接 USB-TTL 按文末「串口恢复」步骤刷 `factory.bin` 救回。
> 5. 确认以上无误且愿意继续后，用细针或卡针按设备背面的 **`RESET` 小孔**，连续执行 **3 次长按**：
>    - **按住约 3 秒 → 松开约 0.5 秒**
>    - **再按住约 3 秒 → 松开约 0.5 秒**
>    - **再按住约 3 秒 → 松开**
>    - 注意：每次按住落在 **2～5 秒**，两次松开间隔**不要超过 2 秒**，不要合并成一次长按。
> 6. 进入原厂 OTA 模式会立即擦除备用分区，后续刷机过程中**切勿断电**。
>
> 请确认是 **`BRY88AB151K` 原厂固件**、知悉上述风险、说明要刷 **「默认 19.2」** 还是 **「树色版」**，且戳完 RESET 后回复 **「准备好了」**。我会按你的选择先确保固件已校验（如选树色版会在切网前先下载校验），再自动切换 Wi-Fi 连上大金热点开始刷机。

> **AI 执行提示**：若用户选择了「树色版」且 `./daikin-ota-work/daikin-air-shuse-v1.0.0-en.ota.bin` 尚未下载，**必须先在当前有网状态下完成下载与 `--check-only` 校验**，然后再进入 Phase 2 切换 Wi-Fi！

---

## Phase 2：AI 自动扫描并连接大金原厂热点（`daikin!*`）

收到用户明确确认型号/原厂固件并回复「准备好了」后，AI 自动执行以下 Wi-Fi 扫描与连接流程：

1. 扫描周围以 **`daikin!`** 开头的 Wi-Fi SSID（如暂未扫到，间隔 3 秒重试最多 5 次；若同时扫到多台 `daikin!*`，列出 SSID 和 BSSID 请用户指定一台）。
   - **Windows 扫描提示**：`netsh wlan show networks` 默认只读系统缓存，若连续 2 次未扫到新热点，提示用户点击系统右下角 Wi-Fi 图标刷新列表后再重试。
2. 使用原厂默认密码 **`12345678`** 连接该热点：

   **Windows PowerShell（必须使用 `user=all` Profile 避免非交互/SSH 会话下返回 `0x57`；使用 `-Encoding ASCII` 避免 PowerShell 5.1 写入 UTF-8 BOM 导致 XML 解析失败；`<?xml version="1.0"?>` 必须顶格无前导空格）：**
   ```powershell
   # 1) 扫描 daikin! 开头的热点
   netsh wlan show networks mode=bssid

   # 2) 将 <DAIKIN_SSID> 替换为实际扫到的完整 SSID（如 daikin!xxxxxxxx），写入临时 Profile 并连接
   $ssid = "<DAIKIN_SSID>"
   $xmlPath = ".\daikin-ota-work\daikin-stock-profile.xml"
@"
<?xml version="1.0"?>
<WLANProfile xmlns="http://www.microsoft.com/networking/WLAN/profile/v1">
  <name>$ssid</name>
  <SSIDConfig><SSID><name>$ssid</name></SSID></SSIDConfig>
  <connectionType>ESS</connectionType>
  <connectionMode>manual</connectionMode>
  <MSM>
    <security>
      <authEncryption>
        <authentication>WPA2PSK</authentication>
        <encryption>AES</encryption>
        <useOneX>false</useOneX>
      </authEncryption>
      <sharedKey>
        <keyType>passPhrase</keyType>
        <protected>false</protected>
        <keyMaterial>12345678</keyMaterial>
      </sharedKey>
    </security>
  </MSM>
</WLANProfile>
"@ | Set-Content -Path $xmlPath -Encoding ASCII

   netsh wlan add profile filename="$xmlPath" user=all
   netsh wlan connect name="$ssid" ssid="$ssid"
   ```

   **macOS：**
   ```sh
   # 查询 Wi-Fi 设备名（通常为 en0）
   WIFI_IF=$(networksetup -listallhardwareports | awk '/Wi-Fi|AirPort/{getline; print $2}')
   # 连接扫到的 daikin! 热点
   networksetup -setairportnetwork "$WIFI_IF" "<DAIKIN_SSID>" "12345678"
   ```

   **Linux（NetworkManager）：**
   ```sh
   nmcli dev wifi rescan
   nmcli -t -f SSID dev wifi list | grep '^daikin!'
   nmcli dev wifi connect "<DAIKIN_SSID>" password "12345678"
   ```

3. 等待 3～8 秒，确认本机无线网卡已连接 `<DAIKIN_SSID>` 且获取到 `192.168.4.x` 地址（目标网关 `192.168.4.1`，提示“无互联网”属正常）。若系统自动切回原 Wi-Fi，重新执行连接命令。

---

## Phase 3：AI 自动探测可接受的原厂版本标签

保持连接 `daikin!*` 热点，运行只握手、0 字节传输的探测命令：

**Windows PowerShell：**
```powershell
py -3 .\daikin-ota-work\daikin_stock_ota.py --probe-versions SV.02.00.01.16 SV.02.00.01.32
```

**macOS / Linux：**
```sh
python3 ./daikin-ota-work/daikin_stock_ota.py --probe-versions SV.02.00.01.16 SV.02.00.01.32
```

- 从输出中提取 **`首个接受标签`**（例如 `SV.02.00.01.21`）。
- 若 `.16`～`.32` 全部返回 `No`（未找到接受标签），自动顺延探测 `SV.02.00.01.33 SV.02.00.01.64`。
- 若遇到超时或连接拒绝，先确认未切网且网关为 `192.168.4.1`；若仍失败，回到 Phase 1 请用户重新执行 RESET 手势。

---

## Phase 4：上传所选固件

将 `<ACCEPTED_VERSION>` 替换为 Phase 3 探测到的**首个接受标签**，按用户在 Phase 1 选择的版本执行上传：

**① 默认推荐：v19.2 米家温湿度计 3 Pro 双模版**

Windows PowerShell：
```powershell
py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-t3pro-v19.2-en.ota.bin --sha256 a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214 --version <ACCEPTED_VERSION>
```

macOS / Linux：
```sh
python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-t3pro-v19.2-en.ota.bin --sha256 a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214 --version <ACCEPTED_VERSION>
```

预期关键输出：`ACK 1249344/1249344 (100%)` 且 `Final response: b'OK'`。

**② 可选测试：树色 SS006 双模测试版（v1.0.0）**

Windows PowerShell：
```powershell
py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-shuse-v1.0.0-en.ota.bin --sha256 ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c --version <ACCEPTED_VERSION>
```

macOS / Linux：
```sh
python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-shuse-v1.0.0-en.ota.bin --sha256 ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c --version <ACCEPTED_VERSION>
```

预期关键输出：`ACK 1251040/1251040 (100%)` 且 `Final response: b'OK'`。

- 收到 `Final response: b'OK'` 表示原厂 OTA 服务接受了上传。进入 **Phase 5** 核实设备是否启动。
- **探测后偶发 `8555` 拒连兜底**：Phase 3 探测到首个 `ToDo` 后会直接断开 TCP，部分原厂机可能因此退出 8555 监听。若紧接着执行 Phase 4 报 `8555` 连接失败或超时，请让用户重按一次「按住 3 秒 → 松开 0.5 秒 × 3 次」手势，**直接复用已探出的 `<ACCEPTED_VERSION>` 运行 Phase 4**（无需重跑 Phase 3）。
- 若出现 `NG`、ACK 异常或传输中途断开，**立即停止**，将完整终端日志回报给用户，提醒用户保持设备通电观察。

---

## Phase 5：验证设备启动

设备接受上传后会尝试从刚写入的应用槽重启。启动后，ESPHome 可在未连上已配置 Wi-Fi 时提供开放热点 **`DAIKIN Fallback Hotspot`**。

AI 自动执行以下步骤：

1. 等待设备重启并扫描 **`DAIKIN Fallback Hotspot`**。ESPHome 默认可能等 90 秒才启用备用热点，建议观察约 2 分钟（Windows 若 `netsh` 连续 2 次未扫到新热点，提示用户点开系统右下角 Wi-Fi 图标刷新列表）。若无热点，检查路由器或 Home Assistant 是否已有设备上线，项目版本为所选固件版本（**v19.2：`T3PRO-v19.2-en`** / **树色 SS006：`SS006-v1.0.0-en`**）即可确认启动。若热点、局域网设备均不可用，或串口已确认循环复位，停止无线重试并转到[串口恢复](#串口恢复)。
2. 扫到 **`DAIKIN Fallback Hotspot`** 后连接该开放热点。

   **Windows PowerShell（`user=all` 开放网络 Profile；`-Encoding ASCII` 避免 BOM；`<?xml` 顶格无前导空格）：**
   ```powershell
   $apSsid = "DAIKIN Fallback Hotspot"
   $apXmlPath = ".\daikin-ota-work\daikin-fallback-profile.xml"
@"
<?xml version="1.0"?>
<WLANProfile xmlns="http://www.microsoft.com/networking/WLAN/profile/v1">
  <name>$apSsid</name>
  <SSIDConfig><SSID><name>$apSsid</name></SSID></SSIDConfig>
  <connectionType>ESS</connectionType>
  <connectionMode>manual</connectionMode>
  <MSM>
    <security>
      <authEncryption>
        <authentication>open</authentication>
        <encryption>none</encryption>
        <useOneX>false</useOneX>
      </authEncryption>
    </security>
  </MSM>
</WLANProfile>
"@ | Set-Content -Path $apXmlPath -Encoding ASCII

   netsh wlan add profile filename="$apXmlPath" user=all
   netsh wlan connect name="$apSsid" ssid="$apSsid"
   ```

   **macOS：**
   ```sh
   networksetup -setairportnetwork "$WIFI_IF" "DAIKIN Fallback Hotspot"
   ```

   **Linux（NetworkManager）：**
   ```sh
   nmcli dev wifi rescan
   nmcli dev wifi connect "DAIKIN Fallback Hotspot"
   ```

3. 等待 3～8 秒确认已获取 `192.168.4.x` 地址后，自动用本机默认浏览器打开配置网页 **`http://192.168.4.1/`**：

   **Windows PowerShell：**
   ```powershell
   Start-Process "http://192.168.4.1/"
   ```

   **macOS：**
   ```sh
   open "http://192.168.4.1/"
   ```

   **Linux：**
   ```sh
   xdg-open "http://192.168.4.1/"
   ```

4. 配网页面打开后告知用户设备已启动。配置 Wi-Fi 后，可在 ESPHome 设备信息中核对项目版本（**v19.2：`T3PRO-v19.2-en`** / **树色 SS006：`SS006-v1.0.0-en`**）。
   - 请在刚打开的 **`http://192.168.4.1/`** 页面中选择家庭 2.4GHz Wi-Fi 并输入密码保存；
   - 配网完成后可将电脑切回日常 Wi-Fi；
   - **PM2.5 自动识别、采样间隔与 TVOC 采样**：两个双模固件均已合并 PM2005 与 PM2105 驱动，会根据 I²C 数据帧自动识别，无需手动区分；在设备网页或 Home Assistant 中可通过 **PM2.5 Sampling Interval** 滑条（0–60 分钟）设置持续测量（0）或定时采样停测（1–60）；SGP30 每秒采样用于动态基线补偿，TVOC 正常每 15 秒上报到 Home Assistant；
   - **后续接入**：
     - **Home Assistant**：在「设置 → 设备与服务」中自动发现并添加 ESPHome 设备，或直接访问 `http://<设备IP>/` 进入 Web 后台查看温湿度、CO₂、PM2.5 与 TVOC；
     - **米家 App**：
       - 若刷的是 **v19.2 米家温湿度计 3 Pro 双模版**：打开米家「添加设备」搜索 **米家智能温湿度计 3 Pro（`MJWSD07MMC`）**；需要清除设备端米家绑定时，可在设备 Web 后台点击 **Mi Home Re-pair** 按钮；
       - 若刷的是 **树色 SS006 双模测试版**：打开米家「添加设备」搜索 **「树色空气检测仪（BLE）」**（如设备之前以其他型号绑定过，请先在米家删除旧条目）。测试时建议先看手机直连读数，再关闭手机蓝牙单独检查网关更新；
   - **CO₂ 预热**：CM1106 上电预热约 3 分钟，期间固定显示 `550 ppm`。

---

## 附录 A：本仓库全部可选 G2 OTA 固件清单

以下 **13 个 G2 固件**均位于 `firmware/ota/`。表中记录应用镜像的大小、硬件型号和 SHA-256。原厂启动兼容性须在相同的二级引导和分区环境中验证。三代彩屏版使用自己的 G3 镜像。[G3 固件说明](daikin-g3/README.md)

| 固件路径 | 大小 | 说明 | SHA-256 |
| --- | --- | --- | --- |
| `firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin` | 1,249,344 字节 (1.191 MiB) | BRY88AB151K，v19.2 ESPHome + 米家 3 Pro 双模固件（默认推荐，自动识别 PM2005/PM2105，可调 PM2.5 采样间隔，SGP30 1 秒采样，英文界面，无甲醛） | `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214` |
| `firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin` | 1,251,040 字节 (1.193 MiB) | BRY88AB151K，ESPHome + 树色 SS006 双模测试版（v1.0.0，自动识别 PM2005/PM2105，米家显示温湿度/CO₂/AQI/TVOC，无甲醛；原厂首刷与网关刷新待实机验证） | `ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c` |
| `firmware/ota/daikin-air-t3pro-v19.1-en.ota.bin` | 1,249,344 字节 (1.191 MiB) | BRY88AB151K，历史版本 v19.1 双模固件（自动识别 PM2005/PM2105，可调 PM2.5 采样间隔，英文界面，无甲醛） | `26bf74c404923b66988677bc7eaa0356f32fc5939b1abe57c78e1bb3c1435405` |
| `firmware/ota/daikin-air-t3pro-v18.ota.bin` | 1,248,176 字节 (1.190 MiB) | BRY88AB151K，历史版本 v18 双模固件（自动识别 PM2005/PM2105，无甲醛） | `3ce79a37b3126b9f659ffdd74e8dbbe4a65d2acb415f300058834d021c91780c` |
| `firmware/ota/daikin-air-t3pro-PM2105-v15.ota.bin` | 1,248,000 字节 (1.190 MiB) | BRY88AB151K，旧版 V15 双模固件（仅 PM2105，无甲醛） | `05b4ec5f8d324d2215c41ca3f790e551d02577053995b068f79dcd5902d4a8c1` |
| `firmware/ota/daikin-air-t3pro-PM2005-v15.ota.bin` | 1,248,000 字节 (1.190 MiB) | BRY88AB151K，旧版 V15 双模固件（仅 PM2005，无甲醛） | `1d80b7d348e875470b6df1164880c72090d7284f1703fd64268437e072e68d50` |
| `firmware/ota/daikin-bry88ab151k-2105.bin` | 981,920 字节 (0.936 MiB) | BRY88AB151K，纯 ESPHome，PM2105（黑色塑料壳），无甲醛 | `c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7` |
| `firmware/ota/daikin-bry88ab151k-2005.bin` | 981,920 字节 (0.936 MiB) | BRY88AB151K，纯 ESPHome，PM2005（银色金属壳），无甲醛 | `c06011c831f8d25ca89ba646302f673eb7ba3dedd7a88a1da32c4a7f623e21d5` |
| `firmware/ota/daikin-bry88ab151k-ch2o-2105.bin` | 983,792 字节 (0.938 MiB) | BRY88AB151K，纯 ESPHome，PM2105 + 第三方 ZE08 甲醛模块 | `893df22b818459f825138a27b8f1793559095cfa9d93d28428ac836a7e73cf23` |
| `firmware/ota/daikin-bry88ab151k-ch2o-2005.bin` | 983,792 字节 (0.938 MiB) | BRY88AB151K，纯 ESPHome，PM2005 + 第三方 ZE08 甲醛模块 | `7af4a33ee6049b807548f6bb549aa838538be9122d2194e05c9d0c98987b9b32` |
| `firmware/ota/daikin-bry88ab151k-original-ch2o-2105.bin` | 983,792 字节 (0.938 MiB) | BRY88AB151K，纯 ESPHome，PM2105 + 原装甲醛模块 BRY88HA111 | `c12d106a79f8f3e2bc0599ac102fbd2c2567a969b84cd708bd3b6d36ade7b0f9` |
| `firmware/ota/daikin-bry88ab151k-original-ch2o-2005.bin` | 983,792 字节 (0.938 MiB) | BRY88AB151K，纯 ESPHome，PM2005 + 原装甲醛模块 BRY88HA111 | `84110209ce14e68df41c42c00af57fd641d3caeb5d0e11016811759d2e97a2d3` |
| `firmware/ota/daikin-bry88aa151k.bin` | 982,576 字节 (0.937 MiB) | BRY88AA151K，纯 ESPHome（仅当设备支持相同原厂 OTA 时可用） | `5bbfd5aca1c45c1551befe8ce9456f29a6666f26c6873f61e513915ec0ff0000` |

原厂 OTA 保留原厂引导程序和分区表。报告机的应用槽上限为 **1,572,864 字节（1.5 MiB）**。自行编译时应核对目标设备的应用槽大小，并使用同一引导程序和分区表验证启动。

---

## 附录 B：常见问题与恢复

| 现象 | 检查与处理 |
| --- | --- |
| 扫不到 `daikin!` 热点 | 确认设备运行原厂程序且供电稳定，重新按 Phase 1 节奏执行 3 次长按手势（单次 2～5 秒、间隔 < 2 秒）；某些原厂配网状态下长按可能清配置重启而非进 OTA。 |
| Windows `netsh` 连热点报 `0x57` | 必须使用 `netsh wlan add profile filename="..." user=all`，不要使用 current-user profile。 |
| 已连上 `daikin!` 但 `8555` 超时/拒连 | 检查电脑是否自动切回其他 Wi-Fi、网关是否为 `192.168.4.1`；有串口条件时确认日志出现 `Start OTA Task Suceess, mode 0` 与 `app_ota_server_create success`。 |
| 握手返回 `No` | 通过 `--probe-versions` 向更高版本段探测（如 `.33`～`.64`），同时核对 SHA-256。 |
| 传输中断、ACK 异常或最终 `NG` | 保存终端输出，**保持设备供电**观察状态，勿反复断电重试。 |
| 刷机返回 `OK`，约 2 分钟后仍无热点 | 刷新 Wi-Fi 列表，并检查路由器或 Home Assistant 是否有设备上线。热点和局域网都找不到时，转到[串口恢复](#串口恢复)。 |
| 串口反复出现 `RTCWDT_RTC_RESET` | 保存从上电到两轮复位的串口日志，停止无线尝试，转到[串口恢复](#串口恢复)。 |

## 串口恢复

以下步骤适用于上述 **BRY88AB151K、4 MB Flash** 案例。准备 3.3 V 逻辑电平的 USB-TTL，按主板接线图连接 TX/RX/GND，并在上电时短接 GPIO0 与 GND 进入下载模式。[拆机接线图](README.md#编译以及烧录)

1. 写入前保存本机完整 Flash。以下为 **esptool v5** 语法（若本机安装的是 **esptool v4**，请改用下划线子命令 `read_flash` / `write_flash`），将 `PORT` 换成实际串口（例如 `COM5`）。可再读一份并比较两份 SHA-256。完整备份可能含配网信息，请保存在本地。

   ```sh
   python -m esptool --chip esp32 --port PORT read-flash 0x0 0x400000 daikin-before-recovery.bin
   ```

2. 恢复到 **v19.2 双模 ESPHome** 时，推荐直接将仓库的 v19.2 合并 Factory 镜像通过串口写到 **`0x0`**（大小 `1,314,880` 字节，SHA-256 `382de2f30c63277622614e703986a95ad6c6fd33935b4e7a38f0b898accdfafd`，内置 ESP-IDF `v5.5.6` 二级引导、分区表与 v19.2 应用，已实机串口验证，一步到位无需二次网页 OTA）。若要恢复原厂状态，可改用**这台设备升级前**保存的完整原厂 Flash 备份，写入地址同为 `0x0`。[下载 v19.2 Factory 镜像](firmware/daikin-air-t3pro-v19.2-en.factory.bin)

   ```sh
   python -m esptool --chip esp32 --port PORT write-flash 0x0 firmware/daikin-air-t3pro-v19.2-en.factory.bin
   ```

3. 写入校验通过后，解除 GPIO0 短接并重新上电。确认出现 `DAIKIN Fallback Hotspot` 且能打开 `http://192.168.4.1/` 完成配网，重启后核对项目版本为 `T3PRO-v19.2-en` 即可。

   > 注：仓库仍保留旧版合并镜像 [firmware/daikin-air-sensor-factory.bin](firmware/daikin-air-sensor-factory.bin)（ESP-IDF `v4.4.2`），如使用旧版镜像写入 `0x0`，启动后再通过网页 **OTA Update** 上传 [v19.2 应用镜像](firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin) 同样可行。

如需继续定位原厂兼容性，可在 Issue 中提供脱敏串口日志、二级引导版本、分区表或起始偏移，以及 OTA 文件 SHA-256。日志请保留从上电到两轮复位的完整输出。[上游 Issue #26](https://github.com/louliangsheng/daikin-air-sensor/issues/26)

---

## 参考与致谢

- 原厂免拆 OTA 原理、按键手势与 `daikin_stock_ota.py` 发送器：[IoTCloud Community · 大金 BRY88AB151K 原厂 OTA 安装](https://phicomm-io.github.io/guides/daikin-stock-ota.html)
- OTA 测试时沿用设备现有的二级引导程序。[Espressif 引导兼容性说明](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-guides/bootloader.html#bootloader-compatibility)
- v19.2 双模固件源码与编译说明：[miot-t3pro/esphome/README.md](miot-t3pro/esphome/README.md)
- 上游项目：[louliangsheng/daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor)
- 本仓库固件说明：[firmware/ota/README.md](firmware/ota/README.md) · [miot-t3pro/README.md](miot-t3pro/README.md)
