<p align="center">
  <img src="tools/logo/TASMOTA_Symbol_Vector.svg" alt="Tasmota" width="64">
</p>

<h1 align="center">易微联 ZB-GW03 · 中文网关固件</h1>

<p align="center">Tasmota 16.0.0-r12　·　Zigbee2Tasmota　·　10/100M 以太网　·　MQTT</p>

<p align="center">
  <a href="发布/README.md">固件下载</a>　·
  <a href="#安装前确认">兼容性</a>　·
  <a href="#网页升级">网页升级</a>　·
  <a href="#设备名称和-mqtt-主题">设备命名</a>　·
  <a href="#手机配网">手机配网</a>　·
  <a href="#自行编译">自行编译</a>　·
  <a href="info/zb-gw03/Tasmota.zh-CN.md">Tasmota 中文说明</a>
</p>

本项目由 **人在旅途** 基于 [Tasmota 官方仓库](https://github.com/arendst/tasmota) 修改并维护，面向中国大陆使用易微联 ZB-GW03 的用户。我们优化了中文界面、2.4 GHz Wi-Fi 配网、国内授时和 Zigbee 设备管理。欢迎大家在[定制版仓库](https://github.com/dabashanwangluo/tasmota)一起修改和完善。

通过局域网查看设备、电量、信号与最近上报时间，按节点查看 Zigbee 拓扑。管理页的脚本、图标与样式随固件提供，不依赖外部 CDN。

**[查看 16.0.0-r12 发布说明和升级包](发布/16.0.0-r12/README.md)**　·　[全部版本](发布/README.md)

## 管理界面

点「关于」可以查看项目说明、维护者、定制版源码、官方仓库和开源协议。上方可切换「关于项目」「固件升级」「还原配置」。右上角「升级」仍直达文件上传页。仓库链接仅在点击时访问 GitHub。

电脑使用左侧导航，手机使用顶部导航。点「设备管理」切换「设备列表」和「设备加入」。升级入口在网关名称前，宽屏右上角显示固件版本，手机可在「概览 → 设备信息」查看。按 Ctrl / ⌘ + K 快速查找。页面样式、拓扑和交互脚本均内置。

内容区已取消重复的「主菜单」按钮。可从导航栏返回概览。没有导航栏的独立结果页保留返回链接。通用包不预设管理密码，请到「设置 → 其他设置」设置独立密码。

### V1.4 板型

[ZB-GW03 V1.4](https://github.com/syssi/esphome-zb-gw03#supported-devices) 的[串口和引脚](https://github.com/syssi/esphome-zb-gw03/blob/main/packages/core.yaml)、[以太网配置](https://github.com/syssi/esphome-zb-gw03/blob/main/packages/ethernet.yaml)与本项目既有的 [V1.2 引脚模板](https://templates.blakadder.com/ewelink_ZB-GW03.html) 一致。r11 采用 V1.4 模板名，首次升级只校正原名为 ZB-GW03-V1.2 且已启用、完整引脚和网口参数均匹配的标准模板。不会改写自定义引脚、重建 Zigbee 网络或更换协调器固件。模板名称不能自动识别电路板版本。

### 通用模块如何启用 Zigbee

1. 先确认硬件为易微联 ZB-GW03 V1.4 和原生 EZSP v8 协调器。备份配置、原 Zigbee 网络和设备资料。已有正常配置的网关直接跳过本节。
2. 如果升级后仍是未配置的 ESP32-DevKit，等网关稳定运行至少 12 秒，在「设备管理」确认板型和备份，再点「启用并重启」。它会使用固定模板，配置 TX 2、RX 4、115200 串口及 LAN8720 网口参数，保留原 Wi-Fi 与 MQTT 设置。单纯打开页面不会切换模块。
3. 重启后回到「设备管理」，等待协调器连接。正在启动时页面每 10 秒复查一次，最多 6 次。已配置其他引脚时，快捷启用不会覆盖原配置。请到「设置 → 其他设置」核对模板与启用选项。
4. 如果提示原网络恢复异常，先核实原协调器和备份。串口或握手异常时检查供电、占用及协调器协议。不要连续重启、恢复出厂、修改信道或强制重新配对。

### 身份与清理

- 有效设备以完整 64 位 IEEE 区分。短地址可能变化。搜索支持设备名、型号、IEEE 和短地址。删除前核对两种地址，配对或拓扑刷新期间暂停删除。确认删除只移除网关记录，设备再次通信后可能重现。
- 选择「改名」，保存自定义名称或留空恢复默认。限 31 个 UTF-8 字节，通常可填 10 个汉字。无自定义名时，ZB-TTS01 显示为「语言播报器」，ZB-SW01 显示为「电源开关」。默认中文名只用于展示。手动改名会更新 [ZbName](https://tasmota.github.io/docs/Zigbee/#setting-friendly-name)，请核对使用设备名的 MQTT 主题、自动化规则和订阅。
- 最近 5 分钟收到过设备通信显示「在线」。满 5 分钟未收到通信，或没有可靠的历史记录，显示「离线」。门锁、开关、播报器和传感器共用这套规则。休眠中或长时间不主动上报的设备也可能显示离线，网关不会因此删除设备。 设备页在前台时每 5 分钟读取一次网关记录，每台设备按各自的通信时间到期切换。网关不会逐台查询。设备增减后请点「刷新」。
- IEEE 全零先隐藏并尝试补查。全网补查最多每 10 秒一次，单条按 2、5、30 分钟的间隔退避。满足连续就绪 1 小时、至少 3 次补查和末次等待 5 分钟后，每 5 分钟检查一次可清理记录。配对、拓扑刷新和协调器启动期间暂停。
- 启动时恢复的无时间、无信号、无端点且从未听到通信的纯空记录，最快约 1 小时清理。已有通信时间的记录需至少 10 天无通信。运行中新建的无时间空记录也需观察至少 10 天。有名称、有效型号或厂商、配置、电池信息、待处理任务等证据的记录保留。只清理符合条件的本地记录，不发退网指令。
- 达到 30 台已识别设备时提示通信负载和拓扑耗时。当前拓扑任务按每个有效短地址 2 秒、另加约 6 秒排程，30 台约需 66 秒。请分批配对，错开集中上报。含待确认项达 200 条时另提示备份。存储格式最多恢复 250 条，实际容量取决于存储空间、名称和端点，不能据此推算无线直连上限。
- 点「信号 LQI」后的问号可查看本地说明。2.4 GHz Wi-Fi 可优先测试 20 MHz 带宽，按现场拥塞和网关显示的 Zigbee 信道选择错开的 Wi-Fi 信道。请先改善摆放和常供电路由节点覆盖，保留已经配对的 Zigbee 信道。参考 [Silicon Labs 无线共存建议](https://docs.silabs.com/zigbee/8.2.2/multiprotocol-wifi-coexistence-fundamentals/03-unmanaged-coexistence)和 [ESP32 Wi-Fi 带宽说明](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32/api-guides/wifi.html)。
- 中国大陆配置沿用 GW03 的 Wi-Fi 启动逻辑。遇到 IDF 默认世界区域时启用 CN 自动策略，保留显式配置，并允许接入点协商。已配对 Zigbee 网络继续使用原设置。此版本未提高发射功率，也未修改协调器或终端固件。
- 打开「设备加入」不会启动配对。需要添加新设备时再点「允许加入 60 秒」，完成后可提前停止。信号是上次上报的 LQI，休眠时间长不能单独用于判断离线。

## 无线网络设置

点「Wi-Fi」或进入「设置 → WiFi 设置」。电脑宽屏左侧列出附近的 2.4 GHz 网络，右侧填写连接信息。小屏会改成上下两段。选中项带勾，标有「已连接」的才是网关当前的无线连接。已接通网线时可保留有线连接。

1. 点选网络名称，或点「手动输入」。信道和信号强度只用于参考。点「重新扫描」会重载页面，有未保存的编辑时会先询问。
2. 换网络时填写对应密码。未修改的密码沿用原值。展开「高级设置」可填写备用网络及网关主机名。仅展开或折叠不会保存。
3. 已联网时点「保存并重启」，首次配网时点「连接 Wi-Fi」。更换网络后 IP 地址可能改变，必要时在路由器的设备列表中查看新地址。

## 设备名称和 MQTT 主题

**从 r6 或更早版本升级，请先准备好接入平台。** 沿用 r7 的一次性迁移标记，已完成迁移的网关不会再改名。先允许新客户端 ID 和新主题，保留旧订阅，并备份原配置。下表用虚构尾号 `1A2B3C` 举例。

| 项目 | 新默认值或示例 |
| --- | --- |
| 设备名称与昵称 1 | `Dabashan` |
| MQTT 客户端 ID | `DBS_%06X` → `DBS_1A2B3C` |
| 设备主题 | `dabashan_%06X` → `dabashan_1A2B3C` |
| 组主题 1 | `dabashan`，组指令前缀 `cmnd/dabashan/` |
| 完整主题模板 | `%prefix%/%topic%/` |
| 单台指令 / 状态 / 遥测前缀 | `cmnd/dabashan_1A2B3C/`、`stat/dabashan_1A2B3C/`、`tele/dabashan_1A2B3C/` |
| 无线 / 有线主机名 | `dabashan-1A2B3C-2876`、`dabashan-1A2B3C-2876-eth` |
| 临时配网热点 | `DBS-IOT-1A2B3C-7A3F92B1`，最后八位以实机为准 |

设备主题 `tasmota_%06X`、唯一组 `tasmotas` 和默认完整路径三者都匹配才一起切换主题。存在自定义路径、其他组或已用 `dabashans` 时保留现有主题。旧客户端模板 `DVES_%06X` 单独判断，遇到与设备主题重名的情况会跳过冲突项。跟随主题的默认主机名也会变化。固定主机名保留。

设备名和昵称 1 分别匹配 `Tasmota` 或 `dabashan` 时更新，其他名称保留。清除已知的原版默认升级网址，包括指向 ZBBridge Pro 的旧默认值。其他自定义网址保留。若之前手动填写的值和旧默认值完全相同，也会按默认值处理。

启动后打开「MQTT」核对当前设备与组，在平台验证新状态、遥测和单台指令，再撤掉旧订阅。组路径可能影响多台设备。服务器与主题表单分开保存。密码框保持原样表示沿用，清空会删除已存密码。

## 手机配网

**原来能用网线或 Wi-Fi 访问的网关，升级后通常无需重新配网。** 只有在配网模式下才会看到临时热点。网线接通后可从路由器的设备列表找到网关，直接打开管理页面。

1. 在手机的 Wi-Fi 列表中，连接 `DBS-IOT-` 开头、后面带六位设备尾号和八位随机码的热点。例如 `DBS-IOT-1A2B3C-7A3F92B1`。手机若提示无法上网，请选择「继续连接」。若页面未弹出，在浏览器输入 `http://192.168.4.1/`。
2. 选择家里或门店的 **2.4 GHz** 网络，也可手填名称。输入路由器的 Wi-Fi 密码并点「连接 Wi-Fi」，保持页面打开约 10 秒。
3. 看到「Wi-Fi 连接成功」后，记下管理地址。将手机切回刚选的网络，等网关重启后点「打开网关管理」。若配网页已关闭，在浏览器输入记下的地址即可。若地址发生变化，请查路由器设备列表。

[旧版配网成功示例](info/zb-gw03/success.png)

若显示「连接未成功」，请检查网络名、密码、信号和路由器自动分配地址功能。若显示「已保存，连接尚未确认」，请等网关重试后查看路由器设备列表。必要时接入网线检查，避免恢复出厂。

### 热点名称会变吗

正常情况下，首次开启配网热点时生成一个 32 位随机数并保存在网关本机。后续启动重复使用，普通升级保留该值。清空设备存储或存储异常时，名称有可能改变。随机码用来区分同尾号的网关，不是密码，也不能保证绝对不重名。它只用于临时配网热点，MQTT 设备主题仍保留六位尾号。多台网关接入同一服务器前请确认设备主题与客户端标识各自唯一。

本版保留 [r2 的国内授时与配网优化](发布/16.0.0-r2/README.md)以及 [r1 的门锁上报和串口处理](发布/16.0.0-r1/README.md)。升级不会自动开启配对、改信道或控制门锁。

## 安装前确认

| 项目 | 本版本适用范围 |
| --- | --- |
| 硬件 | 易微联 [ZB-GW03 V1.4](https://github.com/syssi/esphome-zb-gw03#supported-devices)，ESP32，4 MB 闪存，LAN8720 |
| 有线网络 | LAN8720，PHY 地址 1，GPIO17 输出参考时钟 |
| Zigbee | EFR32MG21，EZSP 协议 8，115200 波特，使用原生 Zigbee2Tasmota |
| 安装范围 | 只更新 ESP32 主控，包内没有 Zigbee 无线芯片固件 |

**已装 Tasmota 的用户请先打开「信息」页。** 对照本版布局，查看 Flash 大小 4096 KB、safeboot 832 KB、app0 2880 KB、fs 320 KB。星号标记当前启动分区，正常运行时通常是 app0。网页升级不会更新分区表和已有的 [SafeBoot](https://tasmota.github.io/docs/Safeboot/)。旧版软件或自定义分区的显示可能不同。信息缺失、板型不明或使用串口转发时，先核实兼容性，避免直接刷写。电源规格和网口速率无法单独确定板型。

## 网页升级

1. 先按上文准备好 MQTT 权限和订阅，再在备用网关验证。进入「设置 → 备份配置」，确认下载并妥善保管 .dmp 文件。另存 Zigbee 设备资料、网络备份和当前可用固件。普通配置备份不能代替完整的 Zigbee 网络备份。
2. 打开「固件升级 → 通过文件升级」（r7 起可点右上角「升级」），选择 **`tasmota32-zb-gw03-cn-16.0.0-r12.bin`**。请勿上传 ZIP 压缩包或 `.factory.bin` 文件。
3. 只点一次「开始升级」，保持网页打开、供电和网络稳定。使用 v16 单应用分区时，浏览器会在切换到 SafeBoot 后自动继续上传。不要刷新、关闭网页或重复提交。如果一直停在 SafeBoot 或提示失败，请保留画面并停止操作。
4. 重启后进入「概览 → 设备信息」检查版本、网口、MQTT 连接以及原有设备列表，确认能收到新上报。异常时先停止后续操作，保留现场配置。

默认模板只在初始化设置时生效。普通升级保留已保存的模块与引脚。避免为启用模板而恢复出厂、修改 Zigbee 信道或重新配对。

## 已有网关如何改用北京时间

旧网关升级后会保留原来的时间设置。若时间已经正确，或现场使用内网授时，可跳过本节。在网关「控制台」分别输入 `Timezone` 和 `NtpServer` 查询，记下原值。北京时间对应 `+08:00`。

如需调整时区，请先检查定时任务，避免执行时间发生变化。仅修改时区时只输入第一行。需要同时切换授时服务器时，再逐行输入其余三行。

```text
Timezone 8
NtpServer1 ntp.aliyun.com
NtpServer2 ntp.tencent.com
NtpServer3 ntp1.aliyun.com
```

重新查询确认。若需还原，可按相同命令填回记录的原值。

## 自行编译

为保证完整镜像版本一致，构建前将[同版 SafeBoot](https://ota.tasmota.com/tasmota32/release-16.0.0/tasmota32-safeboot.bin) 保存为 `variants/tasmota/tasmota32-safeboot.bin`，或先构建 `tasmota32-safeboot`。

使用 Python 3.12 虚拟环境，在仓库根目录执行以下命令。

```sh
python -m pip install pioarduino==6.2.0 colorama==0.4.6 littlefs-python==0.19.2
pio run -e tasmota32-zb-gw03-cn
```

本次 r12 在基线预编译后复用缓存构建。首次构建与复编的依赖列表可能不同。需要对照本版时，请核对日志中的 `esp-nimble-cpp @ 2.3.3` 及应用大小。

若构建脚本提示缺少 `colorama`，请使用 PlatformIO 核心目录内 `penv` 的 Python 安装 `colorama==0.4.6` 后重试。

构建输出位于 `build_output/firmware/`。开发者可在仓库根目录执行以下命令，运行门锁、串口、设备命名和热点回归并核对应用镜像。回归需要支持 C++17 的主机编译器。

```sh
python tools/zb-gw03/verify.py .
python tools/zb-gw03/verify_topics.py .
python tools/zb-gw03/verify_setup.py .
python tools/zb-gw03/verify_devices.py .
python tools/zb-gw03/verify_radio.py .
python tools/zb-gw03/verify_management.py .
python tools/zb-gw03/verify_board.py .
python tools/zb-gw03/verify_about.py .
python tools/zb-gw03/verify_styles.py . --firmware build_output/firmware/tasmota32-zb-gw03-cn.bin
python tools/zb-gw03/package.py
```

发布脚本从官方版本头与 `ZB_GW03_REVISION` 生成目录和文件名，校验应用分区、镜像、内嵌样式与已知外部依赖，拒绝覆盖内容不同的同名发布文件。重新发布前在[板级配置](tasmota/include/tasmota_configurations_ESP32.h)中递增修订号并重新编译。原始构建文件如下。

| 产物 | 用途 |
| --- | --- |
| `tasmota32-zb-gw03-cn.bin` | 已有兼容 Tasmota 的网页文件升级 |
| `tasmota32-zb-gw03-cn.factory.bin` | 空板或维修用的完整镜像，从 0x0 写入，可能覆盖原有分区和数据 |

## 开源协议与贡献

本定制版基于 [Tasmota v16.0.0](https://github.com/arendst/Tasmota/tree/v16.0.0)，沿用官方的 [GNU GPL 第 3 版（GPL-3.0-only）](LICENSE.txt)。保留 Theo Arends 和其他贡献者的版权声明，第三方组件遵循各自的许可。

2026 年 12 月 13 日，人在旅途更新了 ZB-GW03 中文版的网关导航、项目信息和发布校验。版本号在官方版本后附加修订号。定制目标使用独立的 [PlatformIO 环境](platformio_tasmota_env32.ini) 和 [ESP32 板级配置](tasmota/include/tasmota_configurations_ESP32.h)。

GitHub 默认分支为 `main`。可以在[发布目录](发布/README.md)找到通用固件与校验值，通过对应版本的 Git 标签取得源码。上游 GitHub Actions 配置在本仓库的 `info/zb-gw03/upstream-workflows/` 中以参考文本保存，不会自动运行。

欢迎[反馈问题](https://github.com/dabashanwangluo/tasmota/issues)或[提交改进](https://github.com/dabashanwangluo/tasmota/pulls)。反馈时请说明硬件版本、固件版本和复现步骤，隐去密码、密钥和设备标识。

[上游中文说明](info/zb-gw03/Tasmota.zh-CN.md) · [Zigbee 使用文档](https://tasmota.github.io/docs/Zigbee/) · [升级说明](https://tasmota.github.io/docs/Upgrading/) · [GPL-3.0-only](LICENSE.txt)
