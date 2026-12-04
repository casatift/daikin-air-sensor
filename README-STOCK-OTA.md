# 大金空气传感器免拆无线刷机指南（原厂 OTA 方式）

本文档参考 [IoTCloud Community：大金 BRY88AB151K 原厂 OTA 安装指南](https://phicomm-io.github.io/guides/daikin-stock-ota.html)，介绍如何**无需拆机、无需 USB 转 TTL 串口线**，直接利用大金设备原厂固件内置的 TCP `8555` OTA 服务，将本仓库（`daikin-air-sensor`）的 ESPHome 或 `miot-t3pro` 固件无线刷入设备。

> **重要说明与风险提示**
> - **适用范围**：原厂按键触发 + TCP `8555` 无线 OTA 方案已在 **BRY88AB151K** 原厂固件上实测验证；**BRY88AA151K** 是否具备相同原厂 OTA 服务尚未实测确认，若无法触发热点或服务，请改用 [README.md](README.md) 中的拆机串口刷写方式。
> - **固件类型限制**：**严禁刷入 `firmware/daikin-air-sensor-factory.bin`**（合并 factory 镜像，包含 bootloader 与分区表，非原生应用镜像）。必须使用 `firmware/ota/` 目录下的原生 ESP32 应用镜像（`0xE9` 文件头，且大小不超过原厂单个应用槽上限 **1,572,864 字节 / 1.5 MiB**）。
> - **分区表保留**：此流程保留原厂 bootloader 与分区表，刷入的新固件写入并从第二应用槽（`0x190000`）启动。后续如果自行编译 ESPHome 固件，也必须导出 OTA 应用镜像且体积不超过 **1.5 MiB**。
> - **擦除时机与供电**：**进入原厂 OTA 模式就会立即初始化并擦除备用应用槽**，并非等上传开始才擦除。刷机传输与重启切换期间切勿断电。
> - **备份建议**：如具备拆机串口条件，建议首次操作前先自行保存完整的 4MB Flash 备份（不要使用他人的整片备份覆盖本机身份与配置）。

---

## 目录

- [1. 原理与准备](#1-原理与准备)
- [2. 下载发送器与选择固件](#2-下载发送器与选择固件)
- [3. 本地校验固件镜像](#3-本地校验固件镜像)
- [4. 按键手势进入原厂 OTA 模式](#4-按键手势进入原厂-ota-模式)
- [5. 电脑连接原厂热点](#5-电脑连接原厂热点)
- [6. 探测可接受的原厂版本标签](#6-探测可接受的原厂版本标签)
- [7. 上传 daikin-air-sensor 固件](#7-上传-daikin-air-sensor-固件)
- [8. 配网、验证与免拆切换 PM2.5 固件](#8-配网验证与免拆切换-pm25-固件)
- [9. 常见问题与恢复](#9-常见问题与恢复)
- [10. 参考与致谢](#10-参考与致谢)

---

## 1. 原理与准备

原厂固件通过背面 `RESET` 按钮的特定连按手势进入 OTA 升级模式，拉起 `daikin!` 开头的 Wi-Fi 热点并开放 TCP `8555` 端口。电脑连接该热点后，运行配套 Python 发送器 `daikin_stock_ota.py` 完成握手、版本标签校验、1024 字节分块传输与末尾校验；设备返回 `OK` 后切换启动槽并重启进入新固件。

准备以下环境：

1. 一台正常上电、运行原厂固件的大金空气质量检测仪（稳定供电）。
2. 一台支持 2.4GHz Wi-Fi 的 Windows、macOS 或 Linux 电脑，已安装 **Python 3**（发送器仅使用 Python 标准库，无需 `pip install` 任何第三方依赖）。
3. 在电脑仍能联网时，提前准备好：
   - 配套 Python 发送器：`daikin_stock_ota.py`
   - 本仓库 `firmware/ota/` 中对应的目标 `.bin` 固件文件（可克隆本仓库或直接下载单个固件）

刷机期间电脑无需连接互联网（单无线网卡电脑下载完文件后切到设备热点即可）。

---

## 2. 下载发送器与选择固件

### 2.1 下载配套 Python 发送器

从上游指南直接下载 `daikin_stock_ota.py`（放到本仓库根目录或与固件同一文件夹下）：

- 直链：<https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py>

Windows PowerShell：

```powershell
Invoke-WebRequest -Uri "https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py" -OutFile ".\daikin_stock_ota.py"
```

macOS / Linux：

```sh
curl -fsSL https://phicomm-io.github.io/guides/assets/tools/daikin-stock-ota/daikin_stock_ota.py -o ./daikin_stock_ota.py
```

### 2.2 选择本仓库中的 OTA 固件

本仓库 `firmware/ota/` 下的以下 **9 个固件**均已核验满足原厂 OTA 格式要求（ESP32 `0xE9` 原生应用镜像、`chip_id = 0`、大小均 ≤ 1,572,864 字节、无末尾 3 字节 `End` 块冲突）：

| 固件路径 | 大小 | 适用机型与功能 | SHA-256 |
| --- | --- | --- | --- |
| `firmware/ota/daikin-bry88ab151k-2105.bin` | 981,920 字节 (0.936 MiB) | **BRY88AB151K**，ESPHome，PM2105（黑色塑料外壳），无甲醛模块 | `c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7` |
| `firmware/ota/daikin-bry88ab151k-2005.bin` | 981,920 字节 (0.936 MiB) | **BRY88AB151K**，ESPHome，PM2005（银色金属外壳），无甲醛模块 | `c06011c831f8d25ca89ba646302f673eb7ba3dedd7a88a1da32c4a7f623e21d5` |
| `firmware/ota/daikin-bry88ab151k-ch2o-2105.bin` | 983,792 字节 (0.938 MiB) | **BRY88AB151K**，ESPHome，PM2105 + 第三方 ZE08 甲醛模块 | `893df22b818459f825138a27b8f1793559095cfa9d93d28428ac836a7e73cf23` |
| `firmware/ota/daikin-bry88ab151k-ch2o-2005.bin` | 983,792 字节 (0.938 MiB) | **BRY88AB151K**，ESPHome，PM2005 + 第三方 ZE08 甲醛模块 | `7af4a33ee6049b807548f6bb549aa838538be9122d2194e05c9d0c98987b9b32` |
| `firmware/ota/daikin-bry88ab151k-original-ch2o-2105.bin` | 983,792 字节 (0.938 MiB) | **BRY88AB151K**，ESPHome，PM2105 + 原装甲醛模块 BRY88HA111 | `c12d106a79f8f3e2bc0599ac102fbd2c2567a969b84cd708bd3b6d36ade7b0f9` |
| `firmware/ota/daikin-bry88ab151k-original-ch2o-2005.bin` | 983,792 字节 (0.938 MiB) | **BRY88AB151K**，ESPHome，PM2005 + 原装甲醛模块 BRY88HA111 | `84110209ce14e68df41c42c00af57fd641d3caeb5d0e11016811759d2e97a2d3` |
| `firmware/ota/daikin-bry88aa151k.bin` | 982,576 字节 (0.937 MiB) | **BRY88AA151K**，ESPHome（仅当设备支持相同原厂 OTA 时可用） | `5bbfd5aca1c45c1551befe8ce9456f29a6666f26c6873f61e513915ec0ff0000` |
| `firmware/ota/daikin-air-t3pro-PM2105-v15.ota.bin` | 1,248,000 字节 (1.190 MiB) | **BRY88AB151K**，米家温湿度计 3 Pro 替代固件（PM2105，无甲醛） | `05b4ec5f8d324d2215c41ca3f790e551d02577053995b068f79dcd5902d4a8c1` |
| `firmware/ota/daikin-air-t3pro-PM2005-v15.ota.bin` | 1,248,000 字节 (1.190 MiB) | **BRY88AB151K**，米家温湿度计 3 Pro 替代固件（PM2005，无甲醛） | `1d80b7d348e875470b6df1164880c72090d7284f1703fd64268437e072e68d50` |

> **选型提示**
> 1. **免拆机不知道内部是 PM2005 还是 PM2105？** 没关系。ESPHome 固件中可以先任选 `2105` 或 `2005` 版本刷入；配网成功后如果 PM2.5 无读数或异常，直接在设备 ESPHome Web 页面里通过网页 OTA 上传另一个版本即可，无需拆机也无需再进原厂 OTA。
> 2. **刷入 `miot-t3pro` 固件的注意事项**：原厂 OTA 不会擦除 NVS 分区。根据 [miot-t3pro/README.md](miot-t3pro/README.md)，若残留旧 NVS 数据导致米家 App 添加列表过滤设备，请先尝试长按面板/背面按钮 5 秒恢复出厂；如仍无法绑定，则需按该文档说明使用串口执行 `erase-flash`。
> 3. **自行编译 ESPHome 固件**：请下载编译产物中的 **OTA 格式（`*.ota.bin`）**，不要使用 `*.factory.bin`，并确认文件大小 ≤ `1,572,864` 字节。

---

## 3. 本地校验固件镜像

在连接设备热点之前，先离线校验目标固件的 SHA-256、ESP32 应用头与体积限制。下面以 `firmware/ota/daikin-bry88ab151k-2105.bin` 为例（如选择其他固件，请从第 2.2 节表格替换对应路径和 SHA-256）：

Windows PowerShell：

```powershell
py -3 .\daikin_stock_ota.py .\firmware\ota\daikin-bry88ab151k-2105.bin --sha256 c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7 --check-only
```

macOS / Linux：

```sh
python3 ./daikin_stock_ota.py ./firmware/ota/daikin-bry88ab151k-2105.bin --sha256 c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7 --check-only
```

校验通过后会输出镜像字节数和 SHA-256；若提示找不到 Python，请先安装 Python 3；若提示哈希、格式或大小不匹配，请立即停止并核对文件路径。

---

## 4. 按键手势进入原厂 OTA 模式

设备正常上电并运行原厂程序后，找到**设备背面的 `RESET` 按钮孔**，用合适的细针/卡针轻按孔内按键，连续执行 3 次长按：

1. 按住约 **3 秒**，松开约 **0.5 秒**。
2. 再按住约 **3 秒**，松开约 **0.5 秒**。
3. 再按住约 **3 秒**，松开。

操作要点：
- 每次按住时间需落在 **2～5 秒** 之间；
- 每次松开到下一次按下的间隔**不要达到 2 秒**；
- 不要把三次合并成一次长按，也不要单次超过 5 秒。

> **注意**：在原厂某些配网状态下，长按会触发清配置重启而不是累计 OTA 手势（与原厂内部 `wififlag` 状态有关）。若设备直接重启或未拉起热点，请先观察设备状态，不要反复延长按压时间。

无线刷机不需要接串口；若恰好接了串口排查，成功进入 OTA 模式的日志包含：

```text
Start OTA Task Suceess, mode 0
app_ota_server_create success
```

---

## 5. 电脑连接原厂热点

1. 在电脑的 Wi-Fi 列表中扫描并连接以 **`daikin!`** 开头的设备热点（例如 `daikin!xxxxxxxx`，每台设备后缀不同，可对照本机 MAC 识别）。
2. 输入原厂默认热点密码：**`12345678`**。
3. 连接成功后，电脑通常会通过 DHCP 获得 `192.168.4.2/24`，设备与网关地址固定为 **`192.168.4.1`**。
4. 系统提示“无互联网连接”属正常现象，请保持连接，并确认电脑没有自动切回常用 Wi-Fi。不要再使用刷机前路由器分配的旧 IP。

> Windows 推荐直接通过系统 Wi-Fi 菜单连接；如果在远程 SSH 会话中通过 `netsh` 连接，需使用该热点的 all-users profile（current-user profile 可能返回 `0x57`）。

---

## 6. 探测可接受的原厂版本标签

原厂 OTA 协议只接受**高于设备当前原厂版本**的标签（格式如 `SV.02.00.01.xx`），写死较低标签会被拒绝。在保持连接设备热点的状态下，先执行只握手、不发送固件的探测命令：

Windows PowerShell：

```powershell
py -3 .\daikin_stock_ota.py --probe-versions SV.02.00.01.16 SV.02.00.01.32
```

macOS / Linux：

```sh
python3 ./daikin_stock_ota.py --probe-versions SV.02.00.01.16 SV.02.00.01.32
```

说明：
- 探测模式每次间隔 2 秒，仅发送握手与版本头，**发送固件数据为 0 字节**，遇到首个返回 `ToDo` 的标签或通信异常立即停止，不会自动刷写。
- 典型输出示例：

```text
观察结果：
  最高明确拒绝标签：SV.02.00.01.20
  首个接受标签：SV.02.00.01.21
固件数据发送量：0 字节；不会据此自动执行刷写。
```

记下输出中的**首个接受标签**（如上例中的 `SV.02.00.01.21`），用于下一步上传。若探测出现超时或连接被拒绝，请先按第 9 节排查。

---

## 7. 上传 `daikin-air-sensor` 固件

确认电脑仍连接在 `daikin!` 热点上，执行以下命令上传固件（默认目标为 `192.168.4.1:8555`）。请将其中的 `--version` 替换为第 6 步实际探测到的**首个接受标签**，并将固件路径与 `--sha256` 替换为你的目标固件：

Windows PowerShell：

```powershell
py -3 .\daikin_stock_ota.py .\firmware\ota\daikin-bry88ab151k-2105.bin --sha256 c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7 --version SV.02.00.01.21
```

macOS / Linux：

```sh
python3 ./daikin_stock_ota.py ./firmware/ota/daikin-bry88ab151k-2105.bin --sha256 c288e66ad975e9a15c5470a336ed6054c4b601e1eeb0327a3e72fdb02d23e3b7 --version SV.02.00.01.21
```

> `--version` 只是原厂 OTA 协议的准入标签，不会修改目标固件内容。脚本要求显式传入，不会自动沿用探测结果。

正常传输过程会依次看到：

```text
Kit2 Version Up -> Okey
SV.02.00.01.21 -> ToDo
ACK .../<image bytes> (...%)
Final response: b'OK'
Transfer accepted. Verify the device version after reboot.
```

等待最终返回 `b'OK'` 并让设备自动重启。**请勿使用 `curl` 或 HTTP 客户端手工上传**（原厂 OTA 为专用二进制 TCP 协议，而非网页上传接口），传输与重启期间请保持供电。

---

## 8. 配网、验证与免拆切换 PM2.5 固件

### 8.1 ESPHome 固件首次配网

1. 设备重启进入 `daikin-air-sensor` ESPHome 固件后，使用手机或电脑搜索并连接开放热点：**`DAIKIN Fallback Hotspot`**。
2. 等待自动弹出配网页面，或手动在浏览器打开 **`http://192.168.4.1/`**，选择家里的 2.4GHz Wi-Fi 并输入密码保存。
3. 设备连入家庭路由器后：
   - 可在 **Home Assistant** →「设置」→「设备与服务」中自动发现并添加 ESPHome 设备；
   - 也可直接在浏览器访问 `http://<设备IP>/` 进入 ESPHome Web 界面查看实时读数。

### 8.2 免拆验证与切换固件

- **切换 PM2005 / PM2105 或甲醛版本**：进入设备 Web 界面（`http://<设备IP>/`），使用页面底部的 **OTA Update** 直接上传 `firmware/ota/` 中对应的其他 `.bin` 文件即可，无需重新进入原厂 OTA，也无需拆机。
- **传感器预热与校准**：
  - CO₂ 传感器（CM1106）上电后需预热约 **3 分钟**，期间数值会固定显示 `550 ppm`；
  - 执行 CO₂ 校准（`DAIKIN CO2 Calibration`）前，请先将设备移至室外通风处或 CO₂ 浓度接近 400 ppm 的环境。
- **配网重置**：ESPHome 固件中设备背面 `RESET` 键（GPIO34）已绑定恢复出厂设置，如需重新配网可按一次复位。

### 8.3 如果刷入的是 `miot-t3pro` 固件

请按 [miot-t3pro/README.md](miot-t3pro/README.md#米家添加) 的步骤打开官方米家 App 添加 `MJWSD07MMC`。如因原厂 NVS 残留导致添加失败，先尝试长按面板/背面按钮 5 秒恢复出厂，再重新绑定。

---

## 9. 常见问题与恢复

| 现象 | 检查与处理 |
| --- | --- |
| 找不到 `daikin!` 热点 | 确认设备运行原厂程序且供电稳定，重新按第 4 节节奏执行 3 次长按手势（单次 2～5 秒、间隔 < 2 秒）；原厂 OTA 任务不保证在所有原厂配网状态下都能创建 AP。 |
| 能连上热点，但 `8555` 端口超时或拒绝连接 | 确认电脑未自动切回其他 Wi-Fi，且设备网关确为 `192.168.4.1`；有串口条件时检查是否输出 `Start OTA Task Suceess, mode 0` 与 `app_ota_server_create success`。 |
| 握手返回 `No` / 版本未通过 | 必须先执行第 6 节 `--probe-versions` 探测高于本机当前版本的标签；同时核对固件路径与 SHA-256。 |
| 提示非 ESP32 应用镜像或超过 1.5 MiB | 检查是否误选了 `firmware/daikin-air-sensor-factory.bin`；必须改用 `firmware/ota/` 下的原生应用镜像（≤ 1,572,864 字节）。 |
| 传输中断、ACK 异常或最终返回 `NG` | 保存终端输出，**保持设备通电**观察是否重启回原系统；切勿反复热拔插电源。 |
| 返回 `OK`，但未出现 `DAIKIN Fallback Hotspot` | 耐心等待约 15～30 秒让设备完成重启并重新扫描 2.4GHz Wi-Fi；若刷入的是 `miot-t3pro` 固件，该固件不会开启 Wi-Fi 热点，请直接用米家 App 蓝牙搜索。 |
| 刷机后无法启动 | 停止继续尝试无线升级，按 [README.md](README.md#编译以及烧录) 拆机短接 `GPIO0-GND` 进入串口 BOOT 模式，刷写 `firmware/daikin-air-sensor-factory.bin` 或使用自己提前备份的完整 4MB Flash 恢复。 |

---

## 10. 参考与致谢

- 原厂免拆 OTA 原理、按键手势与 `daikin_stock_ota.py` 发送器脚本：[IoTCloud Community · 大金 BRY88AB151K 原厂 OTA 安装](https://phicomm-io.github.io/guides/daikin-stock-ota.html)
- 本仓库上游项目：[louliangsheng/daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor)
- 本仓库固件说明：[firmware/ota/README.md](firmware/ota/README.md) · [miot-t3pro/README.md](miot-t3pro/README.md)
