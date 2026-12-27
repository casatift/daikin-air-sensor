## 大金空气传感器
下图为BRY88AB151K版，其右上为甲醛扩展侧盖，向后滑动打开；不带甲醛字样的为BRY88AA151K版，不支持甲醛扩展

<img src="https://raw.githubusercontent.com/louliangsheng/daikin-air-sensor/main/image/BRY88AB151K.jpg" width="300">

## 二代 ESPHome + 米家通用版 v20.1

适用于 **BRY88AA151K**（串口线刷 Factory 镜像）和**未装甲醛模块的 BRY88AB151K**（支持[原厂免拆 OTA](README-STOCK-OTA.md)或已装 ESPHome 网页 OTA）。两种镜像使用相同的应用，自动识别 AA / AB 主板和 PM2005 / PM2105，米家型号可在 **米家智能温湿度计 3 Pro** 和 **树色 SS006** 之间自由切换。请勿用于三代彩屏或带甲醛模块的机器。

| 使用场景 | 下载文件 | 写入方式 |
| --- | --- | --- |
| 原厂 AB 机免拆首刷 / 已装 ESPHome 网页升级 | [OTA 应用镜像](https://raw.githubusercontent.com/casatift/daikin-air-sensor/v20.1/firmware/ota/daikin-air-aa-ab-v20.1-en.ota.bin) | AB 原厂机按 [AI 免拆指南](README-STOCK-OTA.md) 刷入；已装 ESPHome 在网页 **OTA Update** 上传 `.ota.bin` |
| **AA 版串口线刷** / AB 串口首刷或救砖 | [线刷 Factory 镜像](https://github.com/casatift/daikin-air-sensor/releases/download/v20.1/daikin-air-aa-ab-v20.1-en.factory.bin) | 从 **`0x0`** 写入完整 `.factory.bin`（ESP32、4 MB、DIO、40 MHz），一步到位无需再刷 OTA |

**不要混用两个文件。** 线刷会覆盖引导程序、分区表和部分存储区，可能清除配网、校正和米家绑定。请先备份完整 Flash。v20.1 Factory 已通过镜像校验，尚未实机线刷验证。

[详细安装和切换说明](miot-t3pro/esphome/README-ALL-IN-ONE.md) · [发布页和源码](https://github.com/casatift/daikin-air-sensor/releases/tag/v20.1) · [三代专用固件](daikin-g3/README.md)

### 如何切换 3 Pro 和树色

1. 在 ESPHome 设备网页或 Home Assistant 的 **DAIKIN Mi Home Model (Restart Required)** 下拉框中，选 **Shuse SS006** 或 **Mi Temperature & Humidity Monitor 3 Pro**。**Board Mode** 是大金主板设置，保持 **Auto**。
2. 点击 **DAIKIN Restart**。等设备重新上线，刷新网页，核对 **DAIKIN Active Mi Home Model** 是否显示目标型号。切换无需重新刷机。
3. 米家中的旧设备不会自动改名。若切换前已绑定，先检查关联的自动化，再在米家移除这台大金的旧型号条目。手机靠近设备、打开蓝牙，进入米家 **＋ → 添加设备**，搜索「树色空气检测仪」或「米家智能温湿度计 3 Pro」。
4. **Mi Home Re-pair 会清除当前型号的本地绑定。** 仅在需要重新配对且仍有旧绑定时使用。已经处于待绑定状态（`bound=0`）时直接扫描即可。

3 Pro 在米家显示温度、湿度和 CO₂。树色还显示 PM2.5 换算的 AQI 及 TVOC 估算值。树色的甲醛字段固定为 0，不能用于判断甲醛浓度。两种型号一次启用一个。

已在一台 BRY88AB151K 上确认主板自动识别、ESPHome 读数、3 Pro 绑定成功，以及切换后可扫描到 SS006 的待绑定广播。AA 实机、树色完成绑定、两种型号的手机直连读数和网关持续刷新仍待验证。

## 其他二代固件

- [原生米家 3 Pro 方案](miot-t3pro/)适合只用米家、不需要 ESPHome 的机器。
- [旧版双模固件和编译说明](miot-t3pro/esphome/)保留了 AB 版 v19.2、AA 版 v19.2.1 及树色固定型号版。

## 大金三代彩屏版（BRY88BBA15G）：ESPHome + 米家 3 Pro 双模固件（v2）

大金三代彩屏版（`BRY88BBA15G`）已支持 **ESPHome + 米家 3 Pro 双模**（保留原厂彩屏 MCU 与开放自由 OTA，支持 HA 室外天气/PM2.5 推送、实时调亮度、免打扰与 CO₂/TVOC 校准），并附带 **Windows 本机免拆原厂 OTA 工具**（免 Docker）。详见 [daikin-g3/README.md](daikin-g3/README.md)。

## 无线免拆刷机（原厂 OTA · AI 自动执行版，默认 v20.1）

如果你的未装甲醛模块版 **BRY88AB151K** 仍运行大金原厂固件，可以直接把 [README-STOCK-OTA.md](README-STOCK-OTA.md) 链接贴给具备终端能力的 AI：AI 会自动下载并校验默认 **v20.1 AA/AB 通用双模固件**（`daikin-air-aa-ab-v20.1-en.ota.bin`，支持自动识别主板与 PM2005/PM2105，刷完后可在网页/HA 中免重刷自由切换米家 3 Pro 或树色 SS006），向你确认机型、原厂固件及已知批次风险，引导你戳背面 `RESET` 按钮；你回复“准备好了”后由 AI 自动切 Wi-Fi 连接大金热点刷机，并在重启后自动连上 `DAIKIN Fallback Hotspot` 打开配网网页。

> 注意：目前已实测多台原厂机免拆首刷正常启动（v20.1 已实测完成），各平台也有大量用户反馈刷机成功；目前仅 1 人提交 Issue 反馈老版原厂二级引导（`ESP-IDF v3.3-beta3`）在免拆 OTA 后循环复位。如遇刷完无热点，可按 [README-STOCK-OTA.md#串口恢复](README-STOCK-OTA.md#串口恢复) 直接串口写入 [v20.1 Factory 镜像](firmware/daikin-air-aa-ab-v20.1-en.factory.bin) 一步救回。**`BRY88AA151K`** 请直接用该 [v20.1 Factory 镜像](firmware/daikin-air-aa-ab-v20.1-en.factory.bin) 串口线刷到 `0x0`；已运行 ESPHome 的 AA/AB 设备直接网页 [升级到 v20.1](miot-t3pro/esphome/README-ALL-IN-ONE.md) 即可。

## 旧版 ESPHome 编译与串口烧录
1.按照参考链接[视频教程](https://www.bilibili.com/video/BV1PY4y1y7sE)进行拆解。

2.根据需要将header文件夹中的pm2005.h、pm2105.h、cm1106.h放入ESPHome配置文件夹中，然后根据传感器选择相应的yaml文件编译固件，其中PM2.5传感器银色金属外壳是pm2005，黑色塑料外壳的是pm2105，若没有编译环境，可直接使用firmware文件夹中编译好的factory固件刷写（无甲醛版 BRY88AB151K 推荐直接刷写 [daikin-air-t3pro-v19.2-en.factory.bin](firmware/daikin-air-t3pro-v19.2-en.factory.bin) 到 `0x0`，一步到位直达 v19.2 双模固件）。

3.将Power&IIC排线插到PCB板上，BRY88AB151K版为短接图片中GPIO0两个针脚（其中一个为GND），短接后上电即可进入BOOT刷写模式，然后将图片中的RXD TXD GND连接到USB转TTL刷机板的TX RX GND上，USB插到电脑上，进入[WEB ESPHome](https://web.esphome.io/) 烧录固件；BRY88AA151K版刷机原理相同，需要短接GPIO0和GND进入BOOT后通过芯片U0 RXTX刷写；进入BOOT后PCB板上的LED灯不亮，若无法烧录可尝试对调RXD TXD针脚或一直短接GPIO0/GND并重新上电。

<img src="https://raw.githubusercontent.com/louliangsheng/daikin-air-sensor/refs/heads/main/image/replication.jpg" width="350"><img src="https://i0.wp.com/randomnerdtutorials.com/wp-content/uploads/2018/08/esp32-pinout-chip-ESP-WROOM-32.png" width="430">

4.刷写完成后重新上电，连接DAIKIN Fallback Hotspot热点进行配网，BRY88AB151K版可安装[甲醛模块BRY88HA111](https://mp.weixin.qq.com/s?search_click_id=7568137682827411716-1679579213259-0915290085&__biz=MzI2MTQ1Mzk5NA==&mid=2247507885&idx=1&sn=4e776305cd6160c879ebb7c7b14114b3&chksm=ea58be68dd2f377e69ff886ba1ef2e415e8a3beee49b2b690f129c9dc010533a1c179c52a617&scene=7&clicktime=1679579213&enterid=1679579213&subscene=0&ascene=65&devicetype=iOS16.3.1&version=18002225&nettype=WIFI&lang=zh_CN&countrycode=CN&fontScale=100&exportkey=n_ChQIAhIQqp9dEP%2FcvKNVHjT9MLSoURLbAQIE97dBBAEAAAAAALfEBAuiQiEAAAAOpnltbLcz9gKNyK89dVj0tP45T%2Fk5VwDaZiPSX7nxBsvQzJfAO87KKKXNywrNXQSAgmyxqgaAGN37ms8QtxnxcvyjU5Ec%2FVkE3UVETqpzCG7kW9sFuH2XkRVj5qAT06RIDakT%2BXpfhqK24j9zp3%2Bxuq2SrOr3gwBi3sqsPCcmRKwUZ3zEUPUGofxD%2B4HrNPWxEKcwCH48Rzs49u%2FqjaAQfOjcn9rVs2X2sWnFcLAP3%2BlwZONDO423YffTUZW4811HiZ755Q%3D%3D&pass_ticket=VG%2B%2FH3lCltnJWspHiUjdHQtR83Q%2BxCGYBd2vxTKXFSsgfMHaA28Ud%2BsfO15hWyOYtfamz1JiG7DhYWErlwaccA%3D%3D&wx_header=3)；配网完成后下载firmware/ota文件夹内设备对应固件进行升级，升级后需要重新配网；CO2传感器启动需要大概3分钟，启动期间数值为550ppm；在进行CO2校准时，请确保放入室外或此时CO2浓度足够低。

<img src="https://mmbiz.qpic.cn/mmbiz_png/HhGBahfz4QZ6IMPibRCbowicxMjSgsZNiaCX7C6A6RgkyOuGIbDl0eCWA5cjsypn0RPjo7rjbAhqvtTxANthGQZmw/640?wx_fmt=png&wxfrom=5&wx_lazy=1&wx_co=1" width="450">

## 参考链接
- 感谢C佬的[视频教程](https://www.bilibili.com/video/BV1PY4y1y7sE)
- 感谢[严泽远](https://github.com/nixieclock)大佬的PM2.5传感器[PM2105](http://www.gassensor.com.cn/ParticulateSensor/info_itemid_104.html) Header文件以及各种证件照
- 感谢MiWyf大佬的甲醛传感器[ZE08-CH20](http://style.winsensor.com/pro_pdf/ZE08-CH2O.pdf) [Header文件](https://github.com/miwyf/ze08-ch2o-esphome)
- [CM1106二氧化碳传感器](http://www.gassensor.com.cn/CO2Sensor/info_itemid_94.html) [Header文件](https://github.com/LeoDJ/ESPHome_Nodes)

## 购买链接
不想刷机的老板可以咸鱼搜索用户[是阿辉没错](https://m.tb.cn/h.TiM3dln?tk=4So1eYddumv)，直接购买俺刷好的成品，包含甲醛模块，同时也有兼容原大金APP的甲醛模块单独出售。
