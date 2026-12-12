![Tasmota 标志](../../tools/logo/TASMOTA_FullLogo_Vector.svg#gh-light-mode-only)![Tasmota 标志](../../tools/logo/TASMOTA_FullLogo_Vector_White.svg#gh-dark-mode-only)

Tasmota 是一款适用于 [ESP8266](https://en.wikipedia.org/wiki/ESP8266) 和 [ESP32](https://en.wikipedia.org/wiki/ESP32) 设备的开源固件。你可以**通过网页配置设备、在线升级固件（OTA）、用定时器或规则实现自动化，并按需扩展功能**。通过 **MQTT、HTTP、串口或 KNX**，你可以在本地完成所有控制操作。
_本项目使用 PlatformIO 构建。_

[![GitHub 发布版本](https://img.shields.io/github/release/arendst/Tasmota.svg)](http://ota.tasmota.com/tasmota/release)
[![GitHub 下载量](https://img.shields.io/github/downloads/arendst/Tasmota/total.svg)](https://github.com/arendst/Tasmota/releases/latest)
[![许可证](https://img.shields.io/github/license/arendst/Tasmota.svg)](../../LICENSE.txt)
[![Discord](https://img.shields.io/discord/479389167382691863.svg?logo=discord&logoColor=white&color=5865F2&label=Discord)](https://discord.gg/Ks2Kzd4)

<hr></hr>

**Tasmota 团队声援 _PlatformIO_ 项目的开发者，尤其是 Ivan Kravets，愿他们在推动停战的努力中获得力量。你可以阅读 [PlatformIO 团队的呼吁](https://community.platformio.org/t/platformio-is-ukrainian-project-please-help-us-stop-the-war/26330)，了解如何提供帮助。**

<hr></hr>

## 为什么选择 Tasmota？

Tasmota 最初为 **ESP8266** 和 **ESP8285** 开发，现已支持 ESP32 全系列，包括 **ESP32**、**ESP32-S2**、**ESP32-S3**、**ESP32-C2**、**ESP32-C3**、**ESP32-C5**、**ESP32-C6**、**ESP32-C61** 和 **ESP32-P4**。在具备相应硬件的设备上，还可使用 PSRAM 和 USB/CDC。

你可以使用 MQTT（v3.1.1 或 v5）连接自建的消息代理，也可以通过 TLS 连接 [AWS IoT Core](https://tasmota.github.io/docs/AWS-IoT/) 或 [Azure IoT Hub](https://tasmota.github.io/docs/Azure-IoT-Hub/) 等云服务。设备也能独立运行，无需服务器。

下表列出了 Tasmota 的主要功能及相关文档。

| 功能类别 | 功能说明 |
|---|---|
| **智能家居集成** | 可接入 [Home Assistant](https://tasmota.github.io/docs/Home-Assistant/)、[Domoticz](https://tasmota.github.io/docs/Domoticz/)、[openHAB](https://tasmota.github.io/docs/openHAB/)、[Node-RED](https://tasmota.github.io/docs/NodeRed/)、[KNX](https://tasmota.github.io/docs/KNX/) 等平台，支持通过 [MQTT](https://tasmota.github.io/docs/MQTT/) 在本地或云端集成，云服务包括 [AWS IoT Core](https://tasmota.github.io/docs/AWS-IoT/) 和 [Azure IoT Hub](https://tasmota.github.io/docs/Azure-IoT-Hub/)。详见[智能家居集成](https://tasmota.github.io/docs/Integrations/)。 |
| **Matter 协议** | ESP32 原生支持 Matter，无需 MQTT、集线器或配套应用，即可直接与 Apple Home、Google Home、Amazon Alexa 和 Home Assistant 配对。ESP32 还能将现有的 ESP8266 设备桥接到 Matter 网络。详见 [Matter](https://tasmota.github.io/docs/Matter/)。 |
| **传感器与外设** | 通过 I²C、SPI、1-Wire 和模拟接口支持 150 多种传感器与外设，大多数接线后即可自动识别。可测量温湿度（[DHT11](https://tasmota.github.io/docs/DHT11/)/DHT22、[DS18x20](https://tasmota.github.io/docs/DS18x20/)、[BME280](https://tasmota.github.io/docs/BME280/)、[SHT30](https://tasmota.github.io/docs/SHT30/)）、CO₂ 浓度（[MH-Z19](https://tasmota.github.io/docs/MH-Z19B/)、[SCD4x](https://tasmota.github.io/docs/SCD4x/)）、空气质量和粉尘浓度（PMS5003、SPS30），还能监测能耗（INA219、Eastron SDM）、检测运动（PIR 传感器、毫米波雷达）和测量光照度（[BH1750](https://tasmota.github.io/docs/BH1750/)）等。详见[外设文档](https://tasmota.github.io/docs/Peripherals/)和[设备数据库](https://templates.blakadder.com/)。 |
| **家用设备** | 可用脉冲电机、步进电机或伺服电机驱动[卷帘和百叶窗](https://tasmota.github.io/docs/Blinds-and-Shutters/)，通过[温控器](https://tasmota.github.io/docs/Thermostat/)控制供暖和制冷，还可通过[智能仪表接口](https://tasmota.github.io/docs/Smart-Meter-Interface/)读取支持 SML、OBIS 或 Modbus 的仪表，获取能耗和水电气等用量数据。 |
| **灯光控制** | 可调节[灯泡和灯带](https://tasmota.github.io/docs/Lights/)的亮度、色温和颜色，支持单通道调光器、CT、RGB、RGBW、RGBCW 以及可寻址 LED 灯带（WS2812、SK6812 等）。 |
| **协议桥接** | 支持[红外](https://tasmota.github.io/docs/Tasmota-IR/)收发、[射频（RF）](https://tasmota.github.io/docs/RF-Protocol/)、[DALI](https://tasmota.github.io/docs/DALI/)、[Modbus](https://tasmota.github.io/docs/Modbus-Bridge/)、RS-485、[OpenTherm](https://tasmota.github.io/docs/OpenTherm/)、[TWAI](https://tasmota.github.io/docs/TWAI/)/CAN、[LoRa/LoRaWAN](https://tasmota.github.io/docs/LoRa-and-LoRaWan-Bridge/)、[HDMI-CEC](https://tasmota.github.io/docs/HDMI_CEC/)、[Telegram](https://tasmota.github.io/docs/Telegram/) 和 SMTP 邮件，还提供通用的 Arduino MCU 桥接功能。 |
| **Zigbee 与蓝牙** | 可将 ESP32 用作 [Zigbee](https://tasmota.github.io/docs/Zigbee/) 协调器或 [BLE 网关](https://tasmota.github.io/docs/Bluetooth/)（支持 BTHome），无需额外的集线器即可桥接设备。 |
| **显示屏与触控界面** | 支持[字符屏、图形屏和电子纸屏](https://tasmota.github.io/docs/Displays/)。ESP32 可借助 [LVGL](https://tasmota.github.io/docs/LVGL/) 绘制带动画效果的触控界面，支持电阻式或电容式触控和 SPI 显示面板。[HASPmota](https://tasmota.github.io/docs/HASPmota/) 可通过简单的 JSON 模板构建完整界面，无需编写 LVGL 或 Berry 代码。 |
| **自动化与脚本** | 通过[规则](https://tasmota.github.io/docs/Rules/)和[定时器](https://tasmota.github.io/docs/Timers/)在设备本地实现自动化。[Berry](https://tasmota.github.io/docs/Berry/) 脚本语言可用于编程控制设备的各项功能，也为 LVGL、HASPmota 和动画引擎提供支持。 |
| **网络连接** | 支持有线以太网、[IPv6](https://tasmota.github.io/docs/IPv6/) 和 [Wi-Fi 中继](https://tasmota.github.io/docs/Range-Extender/)模式，内置 [WireGuard VPN](https://tasmota.github.io/docs/Wireguard/) 客户端，方便安全地远程访问。通过 [TasMesh](https://github.com/arendst/Tasmota/blob/development/info/xdrv_57_tasmesh.md) 可与电池供电的节点建立加密的 ESP-NOW 网状网络连接。 |
| **LED 动画** | 动画引擎采用领域专用语言（DSL），可为可寻址 LED 灯带（WS2812、SK6812 等）生成脉冲、呼吸、彗星、闪烁等效果。刷写前可在[在线浏览器模拟器](https://tasmota.github.io/docs/Tasmota-Berry-emulator/index.html)中设计和预览动画。 |
| **音频** | [I2S 音频](https://tasmota.github.io/docs/I2S-Audio_ESP32/)支持麦克风输入、扬声器或 DAC 输出，以及 MP3/AAC/OPUS 流媒体播放。 |
| **更多功能** | 通过 [TuyaMCU](https://tasmota.github.io/docs/TuyaMCU/) 支持涂鸦（Tuya）Wi-Fi/MCU 设备，支持 [Shelly Gen2 模拟](https://tasmota.github.io/docs/Shelly-Emulation/)，为电池供电设备提供[深度休眠](https://tasmota.github.io/docs/DeepSleep/)和[动态休眠](https://tasmota.github.io/docs/Dynamic-Sleep/)，通过[设备组](https://tasmota.github.io/docs/Device-Groups/)保持设备同步。还支持 [ArtNet DMX](https://tasmota.github.io/docs/ArtNet/)，可在 ESP32 上使用 [TensorFlow Lite](https://tasmota.github.io/docs/TFL/) 并编写 [ULP 协处理器](https://tasmota.github.io/docs/ULP/)脚本。内置[文件系统](https://tasmota.github.io/docs/UFS/)，可选用 SD 卡存储。 |

受闪存容量限制，预编译固件无法包含所有功能。部分功能需要[自行编译固件](https://tasmota.github.io/docs/Compile-your-build/)。详情请查阅[完整文档](https://tasmota.github.io/docs)。

<hr></hr>

## 通过浏览器安装

首次安装时，可以使用 [Tasmota 网页安装工具](https://tasmota.github.io/install/)。

如果你喜欢 **Tasmota**，欢迎为项目点亮星标（Star），或派生仓库（Fork）参与开发。

[![GitHub 星标数](https://img.shields.io/github/stars/arendst/Tasmota.svg?style=social&label=Star)](https://github.com/arendst/Tasmota/stargazers)
[![GitHub 派生数](https://img.shields.io/github/forks/arendst/Tasmota.svg?style=social&label=Fork)](https://github.com/arendst/Tasmota/network)
[![捐赠](https://img.shields.io/badge/donate-PayPal-blue.svg)](https://paypal.me/tasmota)

各版本的发布信息见 [RELEASENOTES.md](https://github.com/arendst/Tasmota/blob/master/RELEASENOTES.md)。

根据设备的芯片型号，选择 [ESP8266 / ESP8285 稳定版固件](http://ota.tasmota.com/tasmota/release/)或 [ESP32 系列稳定版固件](http://ota.tasmota.com/tasmota32/release/)。

## 开发版

[![开发版本](https://img.shields.io/badge/development%20version-v16.0.x.x-blue.svg)](https://github.com/arendst/Tasmota)
[![下载开发版](https://img.shields.io/badge/download-development-yellow.svg)](http://ota.tasmota.com/tasmota/)
[![Tasmota 持续集成](https://github.com/arendst/Tasmota/actions/workflows/build_all_the_things.yml/badge.svg)](https://github.com/arendst/Tasmota/actions/workflows/build_all_the_things.yml)
[![开发版构建状态](https://github.com/arendst/Tasmota/actions/workflows/Tasmota_build_devel.yml/badge.svg)](https://github.com/arendst/Tasmota/actions/workflows/Tasmota_build_devel.yml)

详细变更记录见 [CHANGELOG.md](../../CHANGELOG.md)。

如果设备运行正常，现有功能也能满足需求，建议保留当前版本。如果上游稳定版（`master` 分支）在你的设备和配置下运行异常，可以试用最新开发版，确认问题是否已经修复。

上游项目每次向 `development` 分支提交代码并成功编译后，新的二进制固件都会发布到[开发版下载目录](http://ota.tasmota.com/tasmota/)，该地址也可用于 OTA 升级。这些固件基于当前开发代码构建。项目团队会尽可能充分地测试，开发版通常也比较稳定，但很难覆盖数百种设备及其所有配置组合。

**每次更新固件前，请先备份设备配置。** 升级后设备可能无法按预期工作。如果 OTA 升级失败，可能需要通过串口重新刷写固件，请提前做好准备。对于已投入使用或不便接触的设备，即使要升级到稳定版，也应先在测试设备或类似的样机上验证。

## 免责声明

:warning: **当心触电** :warning:

接入交流市电的设备如果安装不当，可能导致触电。若不熟悉安装方法，请联系专业电工。部分国家要求安装时必须有持证电工在场。**安全第一。** 若没有把握，请勿拿自己、家人和住宅的安全冒险。**设备接通交流市电时，严禁拆装、调试设备或通过串口刷写固件。**

对于使用本软件、安装设备，或采纳本站及相关网站成员提供的提示、建议、视频等内容所产生的后果，项目团队不承担任何责任。

## 添加新设备前请先查看模板

如果模块列表中找不到你的设备，请先尝试使用[设备模板](https://tasmota.github.io/docs/Templates)。如果 [Tasmota 设备模板库](http://templates.blakadder.com) 中也没有适用的模板，可以[自行创建模板](https://tasmota.github.io/docs/Templates#creating-your-template)。只有当设备的新功能需要额外编写代码时，才需要向项目提交新增设备的请求。

## 下载并刷写固件

从 [ESP8266 / ESP8285 稳定版目录](http://ota.tasmota.com/tasmota/release/) 或 [ESP32 稳定版目录](http://ota.tasmota.com/tasmota32/release/) 下载适合设备的固件，按照[安装指南](https://tasmota.github.io/docs/Getting-Started)刷写到设备中。

## 自行编译注意事项

自行编译 Tasmota 时，请注意以下几点。

- ESP8285 设备仅支持 **DOUT** 闪存模式。请勿选用 DIO、QIO 或 QOUT，否则设备可能无法启动，看起来像是已经变砖。
- 为了给程序代码留出尽可能多的空间，Tasmota 在 ESP8285 上使用不含 SPIFFS 的 **1M (no SPIFFS)** 链接脚本。
- 如需自定义编译选项，请将 `user_config_override_sample.h` 复制为 `user_config_override.h`，然后在副本中设置需要覆盖的选项。这样下载并编译新版本时就能保留自定义配置。

## 设备配置

安装和配置方法请参阅 [Tasmota 文档](https://tasmota.github.io/docs)中的相关章节。

## 版本迁移

跨主版本升级前，请先查阅[版本迁移路径](https://tasmota.github.io/docs/Upgrading#migration-path)。

**请勿从一个精简版（`minimal`）直接升级到另一个精简版。这样连续升级很可能在某一步失败，届时需要通过串口重新刷写。** 如果必须使用精简版，每次刷入下一版本的精简版前，都应先通过 OTA 升级到与当前精简版版本号相同的完整版。

由于配置数据的更新方式发生过变化，从旧版迁移时请留意以下关键版本，并按迁移路径依次升级。

1. 升级到 **Sonoff-Tasmota 3.9.x**
2. 升级到 **Sonoff-Tasmota 4.x**
3. 升级到 **Sonoff-Tasmota 5.14**
4. 升级到 **Sonoff-Tasmota 6.7.1**（[下载固件](http://ota.tasmota.com/tasmota/release_6.7.1/sonoff.bin)）。注意下载路径中使用的是下划线 `_`，旧版不支持连字符 `-`。
5. 升级到 **Tasmota 7.2.0**（[下载固件](http://ota.tasmota.com/tasmota/release-7.2.0/tasmota.bin)）。

   **此后的版本大幅调整了参数的存储布局。**

6. 升级到 **Tasmota 8.5.1**（[下载固件](http://ota.tasmota.com/tasmota/release-8.5.1/tasmota.bin)）。

   **此后的版本大幅调整了 GPIO 功能的内部表示方式。**

7. 升级到 **Tasmota 9.1**（[下载固件](http://ota.tasmota.com/tasmota/release-9.1.0/tasmota.bin.gz)）。
8. 升级到 **最新稳定版**（[下载固件](http://ota.tasmota.com/tasmota/release/tasmota.bin.gz)）。

虽然回退或降级固件的做法很常见，但由于新版本会新增或修改配置项，项目一直未正式支持这些操作。自 **v9.1.0 Imogen** 起，GPIO 功能的内部表示方式发生了变化。回退时只能恢复到安装 **v9.1.0** 前最后一次保存的 GPIO 配置。

## 获取帮助

<img src="https://user-images.githubusercontent.com/5904370/68332933-e6e5a600-00d7-11ea-885d-50395f7239a1.png" width=150 align="right" />

查看已支持的设备，请访问 [Tasmota 设备模板库](https://templates.blakadder.com)。

如果你在使用 **Tasmota** 时遇到问题，可以查阅文档或向社区求助。

### 官方文档

* [使用文档](https://tasmota.github.io/docs)介绍如何刷写、配置、使用和扩展 Tasmota。
* [常见问题与故障排查](https://tasmota.github.io/docs/FAQ/)汇总了常见问题及解决方法。
* [命令参考](https://tasmota.github.io/docs/Commands)列出了 Tasmota 支持的全部命令及用法。

### 社区支持

* 在 [Tasmota 讨论区](https://github.com/arendst/Tasmota/discussions)提问、提出功能需求或分享项目。
* 加入 [Tasmota 用户聊天室](https://discord.gg/Ks2Kzd4)寻求帮助、排查故障或咨询一般问题，通常能更快得到社区成员的答复。
* [搜索已有问题](https://github.com/arendst/Tasmota/issues)，看看仍在处理或已经关闭的问题中是否有你需要的答案。
* 如果发现 Tasmota 软件缺陷，可以[提交问题报告](https://github.com/arendst/Tasmota/issues/new?template=Bug_report.md)。

### 非官方社区资源

* [Tasmota-DE](https://t.me/TasmotaDE) 是讨论 Tasmota 的德语 Telegram 群组。

## 参与贡献

你可以通过以下方式参与 Tasmota 项目。

- 提交拉取请求（PR），贡献新功能、概念验证原型、语言文件或修复补丁
- 测试新发布的功能并反馈问题
- 捐款支持项目购买开发和测试所需的硬件，或以捐赠表达谢意
- 为尚未收录的功能和设备补充[使用文档](https://tasmota.github.io/docs)

[![捐赠](https://img.shields.io/badge/donate-PayPal-blue.svg)](https://paypal.me/tasmota)

## 致谢

感谢以下贡献者一直以来对项目的支持。

- Sfromis 为用户提供了大量帮助
- Barbudor 为用户提供支持，修复了代码问题并添加了新功能
- David Lang 负责问题的初步处理和代码优化
- Heiko Krupp 编写了 IRSend、HTU21、SI70xx 驱动以及 Wemo/Hue 模拟驱动
- Wiktor Schmidt 集成了 Travis CI
- Thom Dietrich 优化了 PlatformIO 配置
- Marinus van den Broek 为 EspEasy 奠定了基础
- Pete Ba 简化了电能监测器的校准操作
- Lobradov 提供了编译优化建议
- Flexiti 实现了最初的定时器功能
- reloxx13 开发了 [TasmoAdmin](https://github.com/reloxx13/TasmoAdmin) 管理工具
- Joachim Banzhaf 编写了 TSL2561 库和驱动
- Andre Thomas 提供了众多驱动
- Gijs Noorlander 编写了 MHZ19 和 SenseAir 驱动，并更新了 PubSubClient 驱动
- Erik Montnemery 提出了 Home Assistant 自动发现功能的构想，并提供了许多代码优化建议
- Federico Leoni 持续为 Home Assistant 自动发现功能提供支持
- Aidan Mountford 添加了对 HSB 的支持
- Daniel Ztolnai 实现了串口桥接功能
- Gerhard Mutz 编写了多种传感器和显示屏驱动，并实现了日出日落时间计算和脚本功能
- Nuno Ferreira 编写了 HC-SR04 驱动
- Adrian Scillato 修复了包括安全问题在内的多项缺陷，并实现和维护了 KNX 功能
- Gennaro Tortone 开发并维护了 Eastron 驱动
- Raymond Mouthaan 维护了 Wemos Wiki 上的资料
- Norbert Richter 开发了 [decode-config.py](https://github.com/tasmota/decode-config) 工具
- Joel Stein、digiblur 和 Shantur Rathore 共同研究了 Tuya 并编写了相关驱动
- Frogmore42 解答了大量问题
- Jason2866 提供了 PlatformIO 技术支持并解答了大量问题
- Blakadder 维护了文档网站并负责模板管理
- Stephan Hadinger 重构了灯光驱动，并增强了对 Hue 模拟、LVGL、Zigbee 和 Berry 的支持
- tmo 设计了 Tasmota 官方标志
- Stefan Bode 编写了卷帘和深度休眠驱动
- Jacek Ziółkowski 开发了 [TDM](https://github.com/jziolkowski/tdm) 管理工具和 [Tasmotizer](https://github.com/tasmota/tasmotizer) 烧录工具
- Christian Staars 添加了对 NRF24L01 和 HM-10 蓝牙传感器的支持
- Paul Diem 添加了对 UDP 组通信的支持
- Jörg Schüler-Maroldt 完成了最初的 ESP32 移植工作
- Javier Arigita 编写了恒温器驱动
- Simon Hailes 扩展了 ESP32 的蓝牙功能
- 还有许多贡献者分享了实用技巧、开发中的成果和概念验证原型，提交了拉取请求（PR），并为项目捐款

## 许可证

本程序采用 GPL-3.0-only 许可证。
