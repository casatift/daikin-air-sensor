# 大金 BRY88AB151K 原厂免拆无线 OTA 刷机指南（AI 自动执行版 · 默认 v20.1）

## 适用范围与已知兼容性提示

- **默认固件：v20.1 AA/AB 通用双模版（`daikin-air-aa-ab-v20.1-en.ota.bin`）**：自动识别大金主板与 PM2005 / PM2105，刷入后可在设备网页或 Home Assistant 中**免重刷自由切换「米家智能温湿度计 3 Pro」或「树色空气检测仪 SS006」**（一次启用一个）。[v20.1 详细使用说明](miot-t3pro/esphome/README-ALL-IN-ONE.md)
- **按机型区分刷入方式与对应镜像（切勿混用 `.ota.bin` 与 `.factory.bin`）**：
  - **`BRY88AB151K`（无甲醛模块版，原厂固件）**：使用 **OTA 应用镜像** `firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin`，直接走本指南的 **AI 原厂免拆无线 OTA** 首刷 v20.1。
  - **`BRY88AA151K`（串口线刷）**：使用 **Factory 合并镜像** [firmware/daikin-air-aa-ab-v20.1-en.factory.bin](firmware/daikin-air-aa-ab-v20.1-en.factory.bin)（`1,333,648` 字节，SHA-256 `062e3043bdca7fbca82af23226ae8b083789183fe4696174e14f5c67e21afaa9`），拆机接 USB-TTL 直接写入 **`0x0`** 一步到位直达 v20.1（内置引导程序、分区表与 v20.1 应用，无需再刷 OTA），详见文末[串口恢复 / AA 线刷指引](#串口恢复)，**不走下方 AB 原厂免拆热点流程**。
  - **已运行 ESPHome、设备网页可访问（AA 或无甲醛版 AB）**：无需走原厂热点流程，直接打开设备网页通过 **OTA Update** 上传 `firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin` 即可。
- **原厂免拆批次兼容性提示（BRY88AB151K）**：
  - **已实测成功**：v20.1 已完成实机测试；此前也已实测多台无甲醛版 `BRY88AB151K` 原厂机免拆首刷正常重启并放出 `DAIKIN Fallback Hotspot` 完成配网，各平台已有大量用户反馈刷机成功。
  - **极少数已知失败案例**：目前仅 1 位用户反馈一台未装甲醛模块的 `BRY88AB151K`（ESP32-D0WDQ6 rev 1.0、4 MB Flash，原厂二级引导 `ESP-IDF v3.3-beta3-187-g97e7c14f4-dirty`）在原厂 OTA 返回 `OK` 后，从 `0x190000` 加载 ESP-IDF 5.5.6 固件时发生 `RTCWDT_RTC_RESET` 循环复位（原因在于原厂 OTA 保留旧版二级引导和分区表）。[上游 Issue #26](https://github.com/louliangsheng/daikin-air-sensor/issues/26)
  - 如遇刷完返回 `OK` 但 2 分钟后无热点或循环复位，可直接按文末[串口恢复](#串口恢复)步骤刷入 `factory.bin`（同步更新二级引导与分区表）救回。

---

## 原厂免拆 OTA 自动执行流程（默认 v20.1 通用双模版）

当用户提供本指南要求刷机时：先确认设备机型与状态（**已装 ESPHome 的 AA/AB 设备直接走网页 OTA 上传 `.ota.bin`；`BRY88AA151K` 请走串口线刷 v20.1 `factory.bin` 到 `0x0`**）。对仍运行原厂固件的无甲醛版 `BRY88AB151K`，AI 直接执行 **Phase 0** 完成发送脚本与默认 **v20.1 通用双模固件**下载和校验，并在 **Phase 1** 引导用户确认机型、原厂固件、老引导风险并戳 `RESET`；用户确认并回复「准备好了」后，立即自动执行 **Phase 2 至 Phase 5**。

### 默认刷入固件与连接参数（v20.1 AA/AB 通用双模版）

| 项目 | 参数 |
| --- | --- |
| 默认无线 OTA 固件（AB 免拆 / 网页升级） | `firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin`（自动识别主板与 PM2005/PM2105；网页/HA 可自由切换米家 3 Pro 或树色 SS006，无甲醛） |
| 固件直链 | `https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin` |
| 固件大小 | `1,268,112` 字节（1.209 MiB，满足原厂单槽 ≤ `1,572,864` 字节 / 1.5 MiB 限制） |
| 固件 SHA-256 | `90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc` |
| 配套串口线刷固件（AA 线刷 / AB 救砖） | `firmware/daikin-air-aa-ab-v20.1-en.factory.bin`（`1,333,648` 字节，SHA-256 `062e3043bdca7fbca82af23226ae8b083789183fe4696174e14f5c67e21afaa9`，仅用于串口写入 `0x0`，切勿用于无线 OTA） |
| 项目版本 | `AA-AB-v20.1-en` |
| OTA 发送器脚本 | `https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py` |
| 原厂 OTA 热点 | `daikin!` 开头（密码 `12345678`，网关与 OTA 服务 `192.168.4.1:8555`） |
| 刷机后新热点 | `DAIKIN Fallback Hotspot`（无密码开放热点，配网页面 `http://192.168.4.1/`） |

### 开始前的检查

1. 确认设备为未装甲醛模块的 **`BRY88AB151K`** 且正在运行大金原厂固件（**`BRY88AA151K` 请用 `firmware/daikin-air-aa-ab-v20.1-en.factory.bin` 串口线刷到 `0x0`**；已运行 ESPHome 的 AA/AB 设备直接走网页 **OTA Update** 上传 `.ota.bin`）。
2. 原厂 OTA 使用 `firmware/ota/` 中的应用镜像（`0xE9` 文件头，大小 ≤ 1.5 MiB）。合并镜像 `firmware/daikin-air-aa-ab-v20.1-en.factory.bin`（或旧版 `firmware/daikin-air-t3pro-v19.2-en.factory.bin`、`firmware/daikin-air-sensor-factory.bin`）仅用于下文的串口线刷/恢复，切勿用于原厂无线 OTA 或网页 OTA。
3. **先联网下文件、再切热点**：必须先在电脑联网状态下完成脚本与固件下载及 `--check-only` 校验，再引导用户操作设备并切换 Wi-Fi。
4. **不要删除用户原有的任何 Wi-Fi 配置**：添加临时 Wi-Fi Profile 时设置手动连接（`connectionMode=manual`），不改动用户常用网络。
5. **不要写死原厂版本标签**：上传前必须先执行 `--probe-versions` 探测高于当前原厂版本的首个接受标签。
6. **严禁使用 `curl` / HTTP 协议上传固件**：必须使用 `daikin_stock_ota.py`，刷写和重启期间提醒用户保持供电、切勿断电。

---

## Phase 0：自动准备与离线校验（电脑联网时执行）

AI 自动完成以下动作（无需询问用户，除非缺少 Python 3 或下载失败）：

1. 识别本机操作系统（Windows / macOS / Linux）、Python 3 命令（Windows 优先 `py -3`，其次 `python`；macOS/Linux 用 `python3`）及无线网卡状态（记录当前已连接的日常 Wi-Fi 名称，便于全部完成后提示用户切回）。
2. 建立工作目录（如 `./daikin-ota-work/`，若当前目录已是本仓库则可直接复用 `firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin`），下载配套发送器与默认 **v20.1 通用双模固件**。

   **Windows PowerShell：**
   ```powershell
   New-Item -ItemType Directory -Force -Path .\daikin-ota-work | Out-Null
   Invoke-WebRequest -Uri "https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py" -OutFile ".\daikin-ota-work\daikin_stock_ota.py"
   Invoke-WebRequest -Uri "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin" -OutFile ".\daikin-ota-work\daikin-air-aa-ab-v20.1-en.ota.bin"
   ```

   **macOS / Linux：**
   ```sh
   mkdir -p ./daikin-ota-work
   curl -fsSL "https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py" -o "./daikin-ota-work/daikin_stock_ota.py"
   curl -fsSL "https://raw.githubusercontent.com/casatift/daikin-air-sensor/main/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin" -o "./daikin-ota-work/daikin-air-aa-ab-v20.1-en.ota.bin"
   ```

3. 执行离线完整性校验（不连接设备）：

   **Windows PowerShell：**
   ```powershell
   py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-aa-ab-v20.1-en.ota.bin --sha256 90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc --check-only
   ```

   **macOS / Linux：**
   ```sh
   python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-aa-ab-v20.1-en.ota.bin --sha256 90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc --check-only
   ```

4. 确认输出 `Image: 1268112 bytes; SHA256 90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc` 后，立即进入 **Phase 1**。

---

## Phase 1：引导用户确认型号/原厂固件并戳 RESET 进入原厂 OTA（此处必须暂停等待用户回复）

AI 向用户发送简洁清晰的确认与操作提示，然后**停止工具调用，等待用户明确确认并回复「准备好了」**（若用户反馈是 `BRY88AA151K`，引导其直接按文末「串口恢复 / AA 线刷」将 `firmware/daikin-air-aa-ab-v20.1-en.factory.bin` 写入 `0x0` 一步直达 v20.1；若已刷 ESPHome，引导其直接网页 OTA Update 上传 v20.1 `.ota.bin`）：

> 发送脚本和默认的 **v20.1 通用双模固件**（`AA-AB-v20.1-en`）已下载并校验通过。刷入后无需重刷即可在网页或 Home Assistant 中自由切换 **米家智能温湿度计 3 Pro** 或 **树色空气检测仪 SS006**。刷机前请先确认以下信息：
> 1. **确认设备型号为 `BRY88AB151K` 且未安装甲醛模块**（该型号右上角有甲醛扩展侧盖；若为 `BRY88AA151K`，不支持原厂无线免拆 OTA，需直接用 `daikin-air-aa-ab-v20.1-en.factory.bin` 拆机串口线刷到 `0x0`）。
> 2. **确认当前为大金原厂固件**且设备正常通电运行（已刷 ESPHome 的 AA/AB 设备直接通过网页 `OTA Update` 上传 v20.1 即可，无需走此流程）。
> 3. **已知风险提示**：原厂免拆 OTA 不会替换设备原有的二级引导程序。目前已实测多台原厂机免拆首刷正常启动，各平台也有大量刷机成功反馈，目前仅 1 人提交 Issue 反馈老版原厂引导（`ESP-IDF v3.3-beta3`）刷后循环复位；如遇刷完无热点，需拆机接 USB-TTL 按文末「串口恢复」步骤刷 `factory.bin` 救回。
> 4. 确认以上无误且愿意继续后，用细针或卡针按设备背面的 **`RESET` 小孔**，连续执行 **3 次长按**：
>    - **按住约 3 秒 → 松开约 0.5 秒**
>    - **再按住约 3 秒 → 松开约 0.5 秒**
>    - **再按住约 3 秒 → 松开**
>    - 注意：每次按住落在 **2～5 秒**，两次松开间隔**不要超过 2 秒**，不要合并成一次长按。
> 5. 进入原厂 OTA 模式会立即擦除备用分区，后续刷机过程中**切勿断电**。
>
> 确认是 **`BRY88AB151K` 原厂固件**、知悉上述风险且戳完 RESET 后，请直接回复我 **「准备好了」**，我会自动切换本机 Wi-Fi 连上大金热点开始刷机。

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

## Phase 4：上传默认固件（v20.1 通用双模版）

将 `<ACCEPTED_VERSION>` 替换为 Phase 3 探测到的**首个接受标签**，执行上传：

**Windows PowerShell：**
```powershell
py -3 .\daikin-ota-work\daikin_stock_ota.py .\daikin-ota-work\daikin-air-aa-ab-v20.1-en.ota.bin --sha256 90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc --version <ACCEPTED_VERSION>
```

**macOS / Linux：**
```sh
python3 ./daikin-ota-work/daikin_stock_ota.py ./daikin-ota-work/daikin-air-aa-ab-v20.1-en.ota.bin --sha256 90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc --version <ACCEPTED_VERSION>
```

预期关键输出：`ACK 1268112/1268112 (100%)` 且 `Final response: b'OK'`。

- 收到 `Final response: b'OK'` 表示原厂 OTA 服务接受了上传。进入 **Phase 5** 核实设备是否启动。
- **探测后偶发 `8555` 拒连兜底**：Phase 3 探测到首个 `ToDo` 后会直接断开 TCP，部分原厂机可能因此退出 8555 监听。若紧接着执行 Phase 4 报 `8555` 连接失败或超时，请让用户重按一次「按住 3 秒 → 松开 0.5 秒 × 3 次」手势，**直接复用已探出的 `<ACCEPTED_VERSION>` 运行 Phase 4**（无需重跑 Phase 3）。
- 若出现 `NG`、ACK 异常或传输中途断开，**立即停止**，将完整终端日志回报给用户，提醒用户保持设备通电观察。

---

## Phase 5：验证设备启动

设备接受上传后会尝试从刚写入的应用槽重启。启动后，ESPHome 可在未连上已配置 Wi-Fi 时提供开放热点 **`DAIKIN Fallback Hotspot`**。

AI 自动执行以下步骤：

1. 等待设备重启并扫描 **`DAIKIN Fallback Hotspot`**。ESPHome 默认可能等 90 秒才启用备用热点，建议观察约 2 分钟（Windows 若 `netsh` 连续 2 次未扫到新热点，提示用户点开系统右下角 Wi-Fi 图标刷新列表）。若无热点，检查路由器或 Home Assistant 是否已有设备上线，项目版本为 **`AA-AB-v20.1-en`** 即可确认启动。若热点、局域网设备均不可用，或串口已确认循环复位，停止无线重试并转到[串口恢复](#串口恢复)。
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

4. 配网页面打开后告知用户设备已启动。配置 Wi-Fi 后，可在 ESPHome 设备信息中核对项目版本为 **`AA-AB-v20.1-en`**，并确认 **DAIKIN Active Board** 与机身型号一致。
   - 请在刚打开的 **`http://192.168.4.1/`** 页面中选择家庭 2.4GHz Wi-Fi 并输入密码保存；
   - 配网完成后可将电脑切回日常 Wi-Fi；
   - **主板与 PM2.5 自动识别、采样间隔与 TVOC 采样**：v20.1 自动识别 AA / AB 主板与 PM2005 / PM2105，无需手动区分；在设备网页或 Home Assistant 中可通过 **DAIKIN PM2.5 Sampling Interval** 滑条（0–60 分钟）设置持续测量（0）或定时采样停测（1–60）；AB 的 SGP30 每秒采样用于动态基线补偿，TVOC 正常每 15 秒上报到 Home Assistant；
   - **自由切换米家型号（3 Pro / 树色 SS006，无需重刷固件）**：配网完成后向用户一并说明下方切换方法；
   - **Home Assistant 接入**：在「设置 → 设备与服务」中自动发现并添加 ESPHome 设备，或直接访问 `http://<设备IP>/` 进入 Web 后台查看全量温湿度、CO₂、PM2.5 与 TVOC；
   - **CO₂ 预热**：CM1106 上电预热约 3 分钟，期间固定显示 `550 ppm`。

### 刷机后自由切换「米家 3 Pro」与「树色 SS006」（无需重刷）

v20.1 固件默认启用 **米家智能温湿度计 3 Pro**，可随时在设备网页（`http://<设备IP>/`）或 Home Assistant 中免重刷切换为 **树色空气检测仪 SS006**（每次启用一个）：

1. 在设备网页或 Home Assistant 找到 **DAIKIN Mi Home Model (Restart Required)** 下拉框，选择：
   - **Mi Temperature & Humidity Monitor 3 Pro**：米家显示温度、湿度、CO₂（蓝牙名 `MJWSD07MMC`）；
   - **Shuse SS006**：米家显示温度、湿度、CO₂，并额外显示 PM2.5 换算的 AQI 与 TVOC 估算值（蓝牙名 `SS006`；甲醛兼容字段固定 `0.00`，不可用于判断甲醛浓度）。
   - **DAIKIN Board Mode** 是大金主板设置，保持 **Auto** 即可。
2. 点击 **DAIKIN Restart** 重启设备；等重新上线后刷新页面，确认 **DAIKIN Active Mi Home Model** 已变为目标型号。
3. **米家 App 重新添加**：米家中的旧设备不会自动改名。若切换前已绑定过旧型号，先检查关联自动化，再在米家移除这台大金的旧型号条目；随后打开手机蓝牙、靠近设备，进入米家 **＋ → 添加设备**，搜索 **「米家智能温湿度计 3 Pro」** 或 **「树色空气检测仪」** 完成绑定。
4. **何时点 `Mi Home Re-pair`**：该按钮会清除当前型号的本地绑定记录，**仅在需要重新配对且设备端仍有旧绑定（日志 `bound=1`）时点击**；若已处于待绑定状态（`bound=0`），直接打开米家扫描即可。

---

## 附录 A：本仓库全部可选 G2 OTA 固件清单

以下 **15 个 G2 固件**均位于 `firmware/ota/`。表中记录应用镜像的大小、硬件型号和 SHA-256。原厂启动兼容性须在相同的二级引导和分区环境中验证。三代彩屏版使用自己的 G3 镜像。[G3 固件说明](daikin-g3/README.md)

| 固件路径 | 大小 | 说明 | SHA-256 |
| --- | --- | --- | --- |
| `firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin` | 1,268,112 字节 (1.209 MiB) | **默认推荐**：AB（原厂免拆 OTA / 网页 OTA）与已装 ESPHome 的 AA 通用双模固件 v20.1（AA 首次线刷请用 `firmware/daikin-air-aa-ab-v20.1-en.factory.bin`），自动识别主板与 PM2005/PM2105，网页/HA 自由切换米家 3 Pro 或树色 SS006（无甲醛） | `90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc` |
| `firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin` | 1,249,344 字节 (1.191 MiB) | BRY88AB151K，历史版本 v19.2 ESPHome + 米家 3 Pro 固定型号双模固件（自动识别 PM2005/PM2105，无甲醛） | `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214` |
| `firmware/ota/daikin-bry88aa151k-t3pro-v19.2.1-en.ota.bin` | 1,255,360 字节 (1.197 MiB) | BRY88AA151K，历史版本 v19.2.1 ESPHome + 米家 3 Pro 固定型号双模固件（需线刷后网页 OTA） | `304baabbfa20612b947165b71b7f347781efa090b5bdf661fc6f2d30ead4097f` |
| `firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin` | 1,251,040 字节 (1.193 MiB) | BRY88AB151K，历史版本 ESPHome + 树色 SS006 固定型号双模固件（v1.0.0，无甲醛） | `ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c` |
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

以下步骤适用于上述 **BRY88AB151K、4 MB Flash** 案例（`BRY88AA151K` 首次线刷打底同样适用）。准备 3.3 V 逻辑电平的 USB-TTL，按主板接线图连接 TX/RX/GND，并在上电时短接 GPIO0 与 GND 进入下载模式。[拆机接线图](README.md#旧版-esphome-编译与串口烧录)

1. 写入前保存本机完整 Flash。以下为 **esptool v5** 语法（若本机安装的是 **esptool v4**，请改用下划线子命令 `read_flash` / `write_flash`），将 `PORT` 换成实际串口（例如 `COM5`）。可再读一份并比较两份 SHA-256。完整备份可能含配网信息，请保存在本地。

   ```sh
   python -m esptool --chip esp32 --port PORT read-flash 0x0 0x400000 daikin-before-recovery.bin
   ```

2. 线刷或恢复到 **v20.1 AA/AB 通用双模版** 时，直接将仓库的 **v20.1 Factory 合并镜像** 通过串口写到 **`0x0`**（大小 `1,333,648` 字节，SHA-256 `062e3043bdca7fbca82af23226ae8b083789183fe4696174e14f5c67e21afaa9`，内置 ESP-IDF `v5.5.6` 二级引导、分区表与 v20.1 应用，**`BRY88AA151K` 线刷与 `BRY88AB151K` 救砖均一步到位，无需再刷 OTA**）。若要恢复原厂状态，可改用**这台设备升级前**保存的完整原厂 Flash 备份，写入地址同为 `0x0`。[下载 v20.1 Factory 镜像](firmware/daikin-air-aa-ab-v20.1-en.factory.bin)

   ```sh
   python -m esptool --chip esp32 --port PORT write-flash 0x0 firmware/daikin-air-aa-ab-v20.1-en.factory.bin
   ```

3. 写入校验通过后，解除 GPIO0 短接并重新上电。确认出现 `DAIKIN Fallback Hotspot` 且能打开 `http://192.168.4.1/` 完成配网，重启后在设备网页核对项目版本为 `AA-AB-v20.1-en` 与 **DAIKIN Active Board**（AA 或 AB），并可在 **DAIKIN Mi Home Model (Restart Required)** 中自由切换米家 3 Pro 或树色 SS006。

   > 注：仓库仍保留旧版合并镜像 [firmware/daikin-air-t3pro-v19.2-en.factory.bin](firmware/daikin-air-t3pro-v19.2-en.factory.bin)（ESP-IDF `v5.5.6`）与 [firmware/daikin-air-sensor-factory.bin](firmware/daikin-air-sensor-factory.bin)（ESP-IDF `v4.4.2`），如使用旧版镜像写入 `0x0`，启动后再通过网页 **OTA Update** 上传 [v20.1 OTA 应用镜像](firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin) 同样可行。

如需继续定位原厂兼容性，可在 Issue 中提供脱敏串口日志、二级引导版本、分区表或起始偏移，以及 OTA 文件 SHA-256。日志请保留从上电到两轮复位的完整输出。[上游 Issue #26](https://github.com/louliangsheng/daikin-air-sensor/issues/26)

---

## 参考与致谢

- 原厂免拆 OTA 原理、按键手势与 `daikin_stock_ota.py` 发送器：[IoTCloud Community · 大金 BRY88AB151K 原厂 OTA 安装](https://phicomm-io.github.io/guides/daikin-stock-ota.html)
- OTA 测试时沿用设备现有的二级引导程序。[Espressif 引导兼容性说明](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-guides/bootloader.html#bootloader-compatibility)
- v20.1 AA/AB 通用双模固件使用说明与编译入口：[miot-t3pro/esphome/README-ALL-IN-ONE.md](miot-t3pro/esphome/README-ALL-IN-ONE.md)
- 旧版双模固件源码与编译说明：[miot-t3pro/esphome/README.md](miot-t3pro/esphome/README.md)
- 上游项目：[louliangsheng/daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor)
- 本仓库固件说明：[firmware/ota/README.md](firmware/ota/README.md) · [miot-t3pro/README.md](miot-t3pro/README.md)
