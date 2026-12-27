# 大金二代 ESPHome + 米家双模固件

## v20.1 通用版

适用于 **BRY88AA151K** 和**未装甲醛模块的 BRY88AB151K**。两种镜像使用相同的应用，自动识别 AA / AB 主板和 PM2005 / PM2105。米家型号可在 3 Pro 和树色 SS006 之间切换。原厂免拆首刷 v20.1 尚未验证。请勿用于三代彩屏或带甲醛模块的机器。

| 使用场景 | 下载文件 | 写入方式 |
| --- | --- | --- |
| 已运行 ESPHome，网页可访问 | [网页升级 OTA](https://raw.githubusercontent.com/casatift/daikin-air-sensor/v20.1/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin) | 在 **OTA Update** 上传 `.ota.bin` |
| USB-TTL 串口首刷或恢复 | [线刷 Factory](https://github.com/casatift/daikin-air-sensor/releases/download/v20.1/daikin-air-aa-ab-v20.1-en.factory.bin) | 从 **`0x0`** 写入完整 `.factory.bin`，ESP32、4 MB、DIO、40 MHz |

**不要混用两个文件。** 线刷会覆盖引导程序、分区表和部分存储区，可能清除配网、校正和米家绑定。请先备份完整 Flash。v20.1 Factory 已通过镜像校验，尚未实机线刷验证。

[安装、型号切换与读数说明](README-ALL-IN-ONE.md) · [编译入口](daikin-air-all-in-one.yaml)

已在一台 BRY88AB151K 上确认主板自动识别、ESPHome 读数、3 Pro 绑定成功，以及切换后可扫描到 SS006 的待绑定广播。AA 实机、树色完成绑定、两种型号的手机直连读数和网关持续刷新仍待验证。

## 旧版 BRY88AB151K 米家 3 Pro v19.2

适用于未加装甲醛模块的 BRY88AB151K。ESPHome 提供温湿度、CO₂、PM2.5 和 TVOC，米家通过蓝牙将设备识别为米家智能温湿度计 3 Pro。固件会根据 I²C 数据帧自动识别 PM2005 或 PM2105。

### v19.2 安装

[下载 v19.2 OTA 固件](../../firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin) · [下载 v19.2 Factory 合并镜像（串口直刷 0x0）](../../firmware/daikin-air-t3pro-v19.2-en.factory.bin)。

- 设备已经运行 ESPHome 且网页可访问时，通过 **OTA Update** 上传 OTA 固件。
- 设备仍在运行大金原厂固件时，可按 [原厂免拆 OTA 指南](../../README-STOCK-OTA.md) 刷入 v19.2。目前已实测 3 台原厂机免拆首刷正常启动，各平台也有大量用户反馈刷机成功，目前仅 1 人提交 Issue 反馈老版原厂引导（`ESP-IDF v3.3-beta3`）刷后循环复位；如遇重启后无热点，请按文档中的[串口恢复](../../README-STOCK-OTA.md#串口恢复)步骤直接刷入 Factory 镜像救回。
- 拆机串口首刷或救砖时，可直接将 `daikin-air-t3pro-v19.2-en.factory.bin` 写入 `0x0`（含 ESP-IDF `v5.5.6` 二级引导与分区表，已实机串口验证，无需先刷旧版再二次 OTA）。

升级后在米家 App 的「添加设备」搜索米家智能温湿度计 3 Pro。需要清除设备端米家绑定时，在设备网页使用 **Mi Home Re-pair** 按钮。

## BRY88AA151K 双模测试版

AA 的 HDC1080（`0x40`）和 PM2.5 传感器（`0x28`）共用 SDA GPIO23、SCL GPIO22。AA 版按原仓库纯 ESPHome 配置使用 50 kHz 的共用总线，每 15 秒读取温湿度。AB 版的 HDC1080 使用独立的 GPIO19/21 总线。

- **ESPHome / Home Assistant** 显示温湿度、CO₂、PM2.5 和 TVOC。PM2005 / PM2105 自动识别，保留 PM2.5 采样间隔滑条。TVOC 取 GPIO34 上 TGS2602 的模拟电压，沿用原 AA 固件的预热、滤波和相对基线换算。页面上的 µg/m³ 为估算值。
- **米家** 添加为米家智能温湿度计 3 Pro，显示温度、湿度和 CO₂。温湿度沿用 HA 的校正结果，AA 默认温度减 1 °C、湿度乘 1.00。升级前手动保存过校正值的设备可在升级后核对这两个设置。

已运行 ESPHome 的 AA 设备可从网页 **OTA Update** 上传 AA 应用镜像。重启后核对项目版本 `T3PRO-AA-v19.2.1-en`。旧 AA 纯 ESPHome 固件的主机名带 MAC 后缀，升级后如旧地址失效，可从路由器查找设备 IP。原厂 AA 的免拆首刷仍待实机验证。

[下载 AA 双模 OTA](../../firmware/ota/daikin-bry88aa151k-t3pro-v19.2.1-en.ota.bin)。镜像为 1,255,360 字节，SHA-256 为 `304baabbfa20612b947165b71b7f347781efa090b5bdf661fc6f2d30ead4097f`。已通过编译和镜像校验，AA 实机读数和米家配对待验证。

构建入口为 [daikin-bry88aa151k-t3pro.yaml](daikin-bry88aa151k-t3pro.yaml)。

```sh
esphome compile daikin-bry88aa151k-t3pro.yaml
```

## 树色 SS006 双模测试版

适用于未安装甲醛模块的 BRY88AB151K。树色测试版沿用 v19.2 的 ESPHome 设备名、HA 实体、网页和 OTA 入口。已有 ESPHome 设备可通过网页 **OTA Update** 上传树色版应用镜像。树色版从原厂固件首刷的兼容性仍待实机验证。

[下载树色版 OTA 固件](../../firmware/ota/daikin-air-shuse-v1.0.0-en.ota.bin)。文件为 1,251,040 字节，SHA-256 为 `ce0e0c659bb769e3fcaeb2221abef2259780106eef3a4ddf4c4525215ed4747c`。固件已通过编译、镜像完整性和数值换算测试，米家配对和网关刷新待实机验证。

### 各端显示的数据

| 数据 | Home Assistant / ESPHome | 米家树色 SS006 |
| --- | --- | --- |
| 温度、湿度 | HDC1080 经现有偏移和系数校正，约每 6 秒更新 | 同一份校正值，单位 °C、%RH |
| CO₂ | CM1106 实测，单位 ppm，约每 6 秒更新 | 同一份 CO₂ 数据，按整数上报 |
| PM2.5 / AQI | PM2005 或 PM2105 的颗粒物浓度，单位 µg/m³ | 将最近一次有效 PM2.5 按 HJ 633-2012 的分段表换算为 0–500 的 AQI。PM2.5 为 35 µg/m³ 时 AQI 为 50，75 µg/m³ 时 AQI 为 100。该指数反映本机当前颗粒物读数 |
| TVOC | SGP30 每秒采样用于基线补偿。约每 15 秒发布一次，数值按 `TVOC Multiply` 和 `TVOC MAX` 处理，单位 µg/m³ | 将同一份发布值除以 1000，单位 mg/m³，四舍五入到 0.01，上限 2.00。HA 显示 400 µg/m³ 时，米家对应 0.40 mg/m³ |
| 甲醛 | 此机型配置无甲醛实体 | 兼容字段固定为 0.00 mg/m³，表示此固件未接入甲醛传感器 |

在持续模式下 PM2.5 每 15 秒读取一次。定时模式下，每次有效测量更新浓度和 AQI，停测期间两端保留最近值。开机取得样本前，米家可能短暂显示占位值（25 °C、50% RH、400 ppm、AQI 0、TVOC 0.00 mg/m³）。

手机直连的常规推送周期为 1 秒，两次测量之间会重复最新读数。手机断开时，蓝牙网关通过广播轮流接收属性。读数变化后 120 秒内，每 0.6 秒轮换一个属性，六项轮播一圈约 3.6 秒。读数稳定后，每个广播时段默认 5 秒，一圈约 30 秒。已有设备保存过 `MiBeacon Min Gap` 时，平稳阶段沿用已保存值。米家页面和历史记录的实际刷新速度以网关及 App 实测为准。

切换型号后，在米家删除旧条目，再添加「树色空气检测仪（BLE）」。首次测试时先查看手机直连读数，再关闭手机蓝牙，单独检查网关更新。

树色版构建入口为 [daikin-air-shuse.yaml](daikin-air-shuse.yaml)，ESPHome 项目版本为 `SS006-v1.0.0-en`。

```sh
esphome compile daikin-air-shuse.yaml
```

## PM2.5 采样间隔

设备网页和 Home Assistant 的 **PM2.5 Sampling Interval** 滑条支持 0–60 分钟。设置即时生效，重启后恢复。

- **0** 为持续测量，ESPHome 每 15 秒读取一次。
- **1–60** 为每隔设定的分钟数启动测量。取得新的有效读数后发送停测指令，并保留最后一次读数。

从 v19 升级时，英文滑条会迁移已保存的间隔。v19.1 已在 PM2005 实机验证网页 OTA、15 分钟设置迁移、采样和停测命令应答。两种帧格式通过模拟测试，PM2105 还待实机验证。

## TVOC 采样与上报

SGP30 每秒采样一次，用于传感器内部的动态基线补偿。TVOC 的 `throttle: 15s` 限制发布间隔，正常情况下每 15 秒通过 ESPHome API 向 Home Assistant 上报一笔读数。[SGP30 数据手册](https://sensirion.com/media/documents/984E0DD5/61644B8B/Sensirion_Gas_Sensors_Datasheet_SGP30.pdf#page=9)

## 编译

保留配置文件与同目录的 `components/`。在本目录使用 ESPHome 2026.11.0 编译。

```sh
esphome compile daikin-air-sensor.yaml
```

编译生成的 `firmware.ota.bin` 是 ESPHome 网页 OTA 与原厂无线 OTA 使用的应用镜像；`firmware.factory.bin` 是包含二级引导、分区表与应用的完整串口合并镜像（写入 `0x0`）。

- **OTA 应用镜像**（`firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin`）：`1,249,344` 字节，SHA-256 `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214`
- **Factory 合并镜像**（`firmware/daikin-air-t3pro-v19.2-en.factory.bin`）：`1,314,880` 字节，SHA-256 `382de2f30c63277622614e703986a95ad6c6fd33935b4e7a38f0b898accdfafd`
