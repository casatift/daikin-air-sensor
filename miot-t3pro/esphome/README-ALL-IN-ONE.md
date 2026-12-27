# 大金 AA / AB 通用双模固件 v20.1

[GitHub 发布页](https://github.com/casatift/daikin-air-sensor/releases/tag/v20.1) · [编译入口](daikin-air-all-in-one.yaml)

适用于 **BRY88AA151K** 和**未装甲醛模块的 BRY88AB151K**。两种镜像使用相同的应用，自动识别 AA / AB 主板和 PM2005 / PM2105。米家型号可在 3 Pro 和树色 SS006 之间切换。原厂免拆首刷 v20.1 尚未验证。请勿用于三代彩屏或带甲醛模块的机器。

| 使用场景 | 下载文件 | 写入方式 |
| --- | --- | --- |
| 已运行 ESPHome，网页可访问 | [网页升级 OTA](https://raw.githubusercontent.com/casatift/daikin-air-sensor/v20.1/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin) | 在 **OTA Update** 上传 `.ota.bin` |
| USB-TTL 串口首刷或恢复 | [线刷 Factory](https://github.com/casatift/daikin-air-sensor/releases/download/v20.1/daikin-air-aa-ab-v20.1-en.factory.bin) | 从 **`0x0`** 写入完整 `.factory.bin`，ESP32、4 MB、DIO、40 MHz |

**不要混用两个文件。** 线刷会覆盖引导程序、分区表和部分存储区，可能清除配网、校正和米家绑定。请先备份完整 Flash。v20.1 Factory 已通过镜像校验，尚未实机线刷验证。

## USB-TTL 串口线刷

1. 从发布页单独下载 `daikin-air-aa-ab-v20.1-en.factory.bin`。v20.1 的源码压缩包内只附带 OTA 文件。核对本页下方的文件大小和 SHA-256。
2. 按[仓库接线说明](../../README.md#旧版-esphome-编译与串口烧录)让 ESP32 进入下载模式。使用 3.3 V 串口电平，确认串口号和 Flash 容量。刷写前先备份完整 4 MB Flash。
3. 使用支持 ESP32 的串口工具，将 **Factory** 文件作为单个镜像写入 **`0x0`**。下例使用 esptool 5，串口号 `COM6` 请按实际情况替换。备份文件名应唯一，确认读取成功后再执行写入。

```sh
python -m esptool --chip esp32 --port COM6 read-flash 0x0 0x400000 daikin-before-v20.1.bin
python -m esptool --chip esp32 --port COM6 write-flash 0x0 daikin-air-aa-ab-v20.1-en.factory.bin
```

4. 等待写入校验通过，断电后解除 GPIO0 与 GND 的短接，再正常上电。若未保留 Wi-Fi 设置，连接 **DAIKIN Fallback Hotspot** 配网。打开设备网页确认主板和米家型号。

Factory 包含引导程序、分区表、OTA 初始化数据和应用。无需再刷一遍 OTA。请勿将 Factory 上传到设备网页，也不要把 OTA 镜像从 `0x0` 写入。

## ESPHome 网页升级

1. 记录原有的校正值和采样间隔，下载 `daikin-air-aa-ab-v20.1-en.ota.bin`。如果下载的是源码压缩包，先解压，固件在 `firmware/ota/`。
2. 用浏览器打开设备 IP，找到 **OTA Update**，选择上面的 `.ota.bin` 后点击 **Update**。等待升级完成和设备重新上线，再刷新页面。
3. 查看 **DAIKIN Active Board**，对照机身铭牌。查看 **DAIKIN Active Mi Home Model**，确认当前米家型号。原型号仍在正常上报时，无需删除设备或重新配对。

首次升级时，若仅有树色绑定记录，自动沿用树色。其余情况默认 3 Pro，包括两种型号都存过绑定的情况。以后优先使用手动保存的选择。

## 切换米家型号

1. 在 ESPHome 设备网页或 Home Assistant 的 **DAIKIN Mi Home Model (Restart Required)** 下拉框中，选 **Shuse SS006** 或 **Mi Temperature & Humidity Monitor 3 Pro**。**Board Mode** 是大金主板设置，保持 **Auto**。
2. 点击 **DAIKIN Restart**。等设备重新上线，刷新网页，核对 **DAIKIN Active Mi Home Model** 是否显示目标型号。切换无需重新刷机。
3. 米家中的旧设备不会自动改名。若切换前已绑定，先检查关联的自动化，再在米家移除这台大金的旧型号条目。手机靠近设备、打开蓝牙，进入米家 **＋ → 添加设备**，搜索「树色空气检测仪」或「米家智能温湿度计 3 Pro」。
4. **Mi Home Re-pair 会清除当前型号的本地绑定。** 仅在需要重新配对且仍有旧绑定时使用。已经处于待绑定状态（`bound=0`）时直接扫描即可。

### 以 3 Pro 切换到树色为例

| 在哪里看 | 选择后、重启前 | 重启后 |
| --- | --- | --- |
| Mi Home Model (Restart Required) | Shuse SS006 | Shuse SS006 |
| Active Mi Home Model | Mi Temperature & Humidity Monitor 3 Pro | Shuse SS006 |
| 米家添加时的蓝牙名称 | MJWSD07MMC | SS006 |

从树色切回 3 Pro 时，在相同的下拉框选 **Mi Temperature & Humidity Monitor 3 Pro**，重启并确认生效。固件分别保存两种型号的绑定资料和广播计数，但使用同一个蓝牙地址。米家端删除旧条目后，切回原型号可能需要重新配对。

## 选哪种型号

| 米家型号 | 适合的需求 | 直连常规推送周期 | 默认广播轮换间隔 |
| --- | --- | --- | --- |
| 米家智能温湿度计 3 Pro | 在米家看温度、湿度和 CO₂ | 15 秒 | 15 秒 |
| 树色空气检测仪 SS006 | 还想看颗粒物换算的 AQI 和 TVOC 估算值 | 1 秒 | 稳定时 5 秒，变化后 120 秒内每 0.6 秒轮换一项 |

上表为固件设置。直连推送需要手机建立蓝牙连接并登录，推送的可能是同一份采样值。广播每次轮换一项属性。两种型号共用手动保存的 **DAIKIN MiBeacon Min Gap**，该值优先于稳定时的默认间隔。米家页面的实际刷新速度还取决于 App 和网关。

## 读数如何产生

| 数据 | ESPHome 和 Home Assistant | 米家 |
| --- | --- | --- |
| 温度、湿度 | AA 每 15 秒采样，默认温度减 1 °C、湿度乘 1.00。AB 每 6 秒采样，默认温度减 6 °C、湿度乘 1.40 | 两种型号都使用校正后的值 |
| CO₂ | CM1106 每 6 秒采样，单位 ppm | 两种型号均上报 CO₂ |
| PM2.5 | 保留浓度，单位 µg/m³。**DAIKIN PM2.5 Sampling Interval** 设为 0 持续测量，每 15 秒读取。1–60 表示定时间隔分钟数，停测期间保留上次有效值 | 仅树色。将最新一次有效读数按 HJ 633-2012 颗粒物分段表折算为 0–500 的 AQI。例如 35 µg/m³ 对应 50，75 µg/m³ 对应 100。这是单次读数换算，不能当作官方综合 AQI |
| TVOC | AA 的 TGS2602 每 3 秒采样，预热、滤波并按相对基线估算。AB 的 SGP30 每秒采样，约每 15 秒发布。两者均按校正系数和上限处理，页面以 µg/m³ 显示，仅供趋势参考 | 仅树色。将发布值除以 1000 后按 mg/m³ 上报，保留两位小数，上限 2.00。HA 显示 400 µg/m³ 时，米家对应 0.40 mg/m³ |
| 甲醛 | 本配置没有甲醛传感器 | 树色的兼容字段固定为 0.00，**不能用来判断甲醛浓度或空气是否安全** |

树色在取得样本前可能显示占位值。请先核对设备网页读数，AA 的 TVOC 至少等一分钟。传感器缺失时，占位值可能持续显示。

## 常见问题

- **选了树色，米家还显示 3 Pro。** 先核对 **Active Mi Home Model**。若仍为 3 Pro，确认下拉框保存后点 **DAIKIN Restart**。若已为树色，按上面的步骤在米家处理旧条目，再添加 SS006。
- **扫描不到。** 确认手机蓝牙和米家的蓝牙权限已开启。先检查米家是否还留有这台大金的旧条目。设备网页日志中，`bound=0` 和 `Unbound discovery frame` 表示固件正在准备待绑定广播。若 `bound=1` 且米家已删除对应条目，核对当前型号后点一次 **Mi Home Re-pair** 再扫。单纯的 `conn=0` 只表示当前没有手机连接。
- **主板显示 Unknown 或温湿度无读数。** AA 的温湿度和 PM2.5 共用 GPIO23/22，AB 的温湿度使用 GPIO19/21。按铭牌在 **DAIKIN Board Mode (Restart Required)** 手动指定主板，点击 **DAIKIN Restart**，再检查 **Active Board**。硬件身份未确认时，固件禁用实体重新配对键和 CO₂ 指示灯。
- **想分开验证手机和网关。** 打开米家设备详情页，观察 ESPHome 日志。出现 `MIoT spec session established` 代表手机已建立会话，需再核对页面读数。关闭手机蓝牙后，用变化的读数检查网关是否继续更新。

## 验证范围和文件校验

已在一台 BRY88AB151K 上确认主板自动识别、ESPHome 读数、3 Pro 绑定成功，以及切换后可扫描到 SS006 的待绑定广播。AA 实机、树色完成绑定、两种型号的手机直连读数和网关持续刷新仍待验证。

项目版本为 `AA-AB-v20.1-en`。Factory 内 `0x10000` 起的应用与已发布的 OTA 逐字节一致。

| 文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| `daikin-air-aa-ab-v20.1-en.factory.bin` | 1,333,648 | `062e3043bdca7fbca82af23226ae8b083789183fe4696174e14f5c67e21afaa9` |
| `daikin-air-aa-ab-v20.1-en.ota.bin` | 1,268,112 | `90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc` |

- 固件已通过整机编译和镜像校验。编译报告的静态 RAM 为 76,204 字节，运行时可用内存以实机为准。

## 从源码编译

发布包使用 ESPHome 2026.11.0 和 ESP-IDF 5.5.6。保留目录结构，在 `miot-t3pro/esphome` 运行以下命令。

```sh
esphome compile daikin-air-all-in-one.yaml
```

`daikin-air-universal.yaml` 和 `daikin-air-sensor.yaml` 是配置依赖。只需编译上述入口。以下命令可在装有 C++17 编译器的环境中检查主板识别和米家型号选择逻辑。

```sh
c++ -std=c++17 -fsyntax-only tests/daikin_board_test.cpp tests/profile_choice_test.cpp
```
