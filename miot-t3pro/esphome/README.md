# 大金 BRY88AB151K · ESPHome + 米家 3 Pro v19.2

适用于未加装甲醛模块的 BRY88AB151K。ESPHome 提供温湿度、CO₂、PM2.5 和 TVOC，米家通过蓝牙将设备识别为米家智能温湿度计 3 Pro。固件会根据 I²C 数据帧自动识别 PM2005 或 PM2105。

## 无线安装

[下载 v19.2 OTA 固件](../../firmware/ota/daikin-air-t3pro-v19.2-en.ota.bin)。

- 设备已经运行 ESPHome 且网页可访问时，通过 **OTA Update** 上传。已有一台设备在串口刷入 Factory 镜像后，通过网页 OTA 成功启动 v19.2。[实机反馈](https://github.com/louliangsheng/daikin-air-sensor/issues/26)
- 设备仍在运行大金原厂固件时，可按 [原厂免拆 OTA 指南](../../README-STOCK-OTA.md) 刷入 v19.2。目前已实测 3 台原厂机免拆首刷正常启动，各平台也有大量用户反馈刷机成功，目前仅 1 人提交 Issue 反馈老版原厂引导（`ESP-IDF v3.3-beta3`）刷后循环复位；如遇重启后无热点，请按文档中的[串口恢复](../../README-STOCK-OTA.md#串口恢复)步骤处理。

升级后在米家 App 的「添加设备」搜索米家智能温湿度计 3 Pro。需要清除设备端米家绑定时，在设备网页使用 **Mi Home Re-pair** 按钮。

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

编译生成的 `firmware.ota.bin` 是 ESPHome 网页 OTA 使用的应用镜像。用于原厂无线首刷时，须在目标设备的原厂引导环境中验证启动。

发布镜像大小为 1,249,344 字节，SHA-256 为 `a18d9c3e5592c8c6f7c59f19c4b30e7fd93b08d515cffb3c4a7b4e0093a71214`。
