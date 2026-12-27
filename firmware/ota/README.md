# 大金 OTA 固件

## v20.1 通用版

[下载 daikin-air-aa-ab-v20.1-en.ota.bin](https://raw.githubusercontent.com/casatift/daikin-air-sensor/v20.1/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin) · [升级、配对和数据说明](../../miot-t3pro/esphome/README-ALL-IN-ONE.md)

适用于已运行 ESPHome 的 BRY88AA151K 和未安装甲醛模块的 BRY88AB151K。在设备网页 **OTA Update** 上传该文件。原厂首刷 v20.1 尚未验证，三代请使用[专用固件](../../daikin-g3/README.md)。

通过 USB-TTL 线刷时，请到发布页下载 [Factory 合并镜像](https://github.com/casatift/daikin-air-sensor/releases/download/v20.1/daikin-air-aa-ab-v20.1-en.factory.bin)，从 `0x0` 写入。请先备份 Flash。切勿将本目录的 `.ota.bin` 写到 `0x0`。Factory 尚未实机线刷验证。

在 **DAIKIN Mi Home Model (Restart Required)** 选择 3 Pro 或 Shuse SS006，点击 **DAIKIN Restart**。确认 **DAIKIN Active Mi Home Model** 显示目标型号后，再到米家添加。旧型号条目不会自动转换。主板选项 **Board Mode** 通常保持 Auto。

文件大小为 1,268,112 字节。SHA-256 为 `90e4b8a5fc365ce7b0ffd4d7a10397ba096e390f7ef1d97aedb6b100d76d5dcc`。

## 旧版与其他型号

点击HomeAssistant设备信息处访问设备，即可进入设备后台进行OTA Update；

固件名字中2105/2005为PM2.5传感器型号，具体型号可查看设备信息-硬件；

加装甲醛模块的需刷写带ch2o固件，其中带original的为原装甲醛模块；

升级前请核对设备型号及对应固件。BRY88AB151K 原厂 OTA 首刷双模固件已有循环复位案例。若重启后无热点、设备网页也无法访问，请参阅[串口恢复步骤](../../README-STOCK-OTA.md#串口恢复)。

升级后可能需要重新配网，若有废弃实体，删除设备重新添加或重启HA后删除实体均可。

以下为单板旧版。带 `t3pro` 的固件支持以米家智能温湿度计 3 Pro 接入米家。

BRY88AA151K 使用单独的 v19.2.1 双模测试包。温湿度和 PM2.5 共用 GPIO23/22，TVOC 使用 AA 的模拟传感器。[下载 AA 双模 OTA](daikin-bry88aa151k-t3pro-v19.2.1-en.ota.bin) · [AA 版数据与安装说明](../../miot-t3pro/esphome/README.md#bry88aa151k-双模测试版)

BRY88AB151K 的 v19.2 固件自动识别 PM2005 和 PM2105，可通过英文滑条设置 PM2.5 采样间隔。SGP30 每秒采样，TVOC 正常情况下每 15 秒上报到 Home Assistant。[下载 v19.2 OTA 固件](daikin-air-t3pro-v19.2-en.ota.bin) · [刷机和编译说明](../../miot-t3pro/esphome/) · [v19.1](daikin-air-t3pro-v19.1-en.ota.bin) · [v18](daikin-air-t3pro-v18.ota.bin)

BRY88AB151K 的树色 SS006 v1.0.0 双模测试版可通过现有 ESPHome 设备网页 OTA。米家上报字段中，颗粒物使用由 PM2.5 换算的 AQI，TVOC 使用 mg/m³。[下载树色版 OTA 固件](daikin-air-shuse-v1.0.0-en.ota.bin) · [数据与更新频率](../../miot-t3pro/esphome/README.md#树色-ss006-双模测试版)

大金三代彩屏版（BRY88BBA15G）请勿刷入二代固件，请使用专属 v2 双模固件：[下载 G3 v2 OTA 固件](daikin-g3-t3pro-v2.ota.bin) · [G3 免拆刷机与编译说明](../../daikin-g3/README.md)
