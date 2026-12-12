<p align="center">
  <img src="tools/logo/TASMOTA_Symbol_Vector.svg" alt="Tasmota" width="64">
</p>

<h1 align="center">易微联 ZB-GW03 · 中文网关固件</h1>

<p align="center">Tasmota 16.0.0-r3　·　Zigbee2Tasmota　·　10/100M 以太网　·　MQTT</p>

<p align="center">
  <a href="发布/README.md">固件下载</a>　·
  <a href="#安装前确认">兼容性</a>　·
  <a href="#网页升级">网页升级</a>　·
  <a href="#设备名称和-mqtt-主题">设备命名</a>　·
  <a href="#手机配网">手机配网</a>　·
  <a href="#自行编译">自行编译</a>　·
  <a href="info/zb-gw03/Tasmota.zh-CN.md">Tasmota 中文说明</a>
</p>

面向已使用 Tasmota 的易微联 ZB-GW03。通过局域网查看设备、电量、信号与最近上报时间，按节点查看 Zigbee 拓扑。管理页的脚本、图标与样式随固件提供，不依赖外部 CDN。

**[查看 16.0.0-r3 发布说明和升级包](发布/16.0.0-r3/README.md)**　·　[全部版本](发布/README.md)

## 界面预览

![网关首页，模拟设备数据](info/zb-gw03/desktop.png)

[手机浅色预览](info/zb-gw03/preview-light.png)　·　[手机深色预览](info/zb-gw03/preview-dark.png)

蓝色主题跟随系统切换浅色和深色。预览使用模拟数据，实际地址以网关显示为准。休眠设备可能很久才上报一次。

## 设备名称和 MQTT 主题

新初始化的网关默认使用 `dabashan`。已部署的网关正常升级后继续使用当前 MQTT 设置。以下示例使用虚构的设备尾号 `1A2B3C`。

| 项目 | 新默认值或示例 |
| --- | --- |
| 设备名称与昵称 1 | `dabashan` |
| 无线主机名 | `dabashan-1A2B3C-2876` |
| 有线主机名 | `dabashan-1A2B3C-2876-eth` |
| MQTT 设备主题模板 | `dabashan_%06X` |
| 设备主题 | `dabashan_1A2B3C` |
| 完整主题模板 | `%prefix%/%topic%/` |
| 指令 / 状态 / 遥测 | `cmnd/dabashan_1A2B3C/`、`stat/dabashan_1A2B3C/`、`tele/dabashan_1A2B3C/` |
| 第一个组主题 | `cmnd/dabashans/` |
| 临时配网热点 | `DBS-IOT-1A2B3C-7A3F92B1`，最后八位以实机为准 |

### 已有网关怎样切换

1. 备份配置。在接入平台上为新路径准备订阅和相应权限，暂时保留旧订阅。
2. 升级后打开「设置 → MQTT 设置」，展开[切换到 dabashan 主题](info/zb-gw03/rename.png)。核对目标名称，确认后再点「切换主题并重启」。此按钮独立于下方表单，不会保存尚未提交的编辑。
3. 等网关重启，在「信息」页核对主机名和主题。在平台更新单台设备的指令路径，确认收到新状态与遥测后再停用旧订阅。组主题供多台设备共用，测试时请使用单台设备的路径。

只有启用 MQTT，并且仍使用旧版默认设备主题 `tasmota_%06X`、唯一组主题 `tasmotas` 和默认完整主题模板时，才会提供切换入口。若新主题与客户端标识相同，入口也会隐藏。已有自定义配置请按部署需求单独核对，无需恢复出厂。

切换会改变设备和组主题。默认主机名随设备主题更新，固定主机名与原有昵称保留。若要更改原来的显示名称，可到「设置 → 其他设置」编辑设备名称与昵称。MQTT 客户端标识、Home Assistant 的发现协议和 Tasmota 版本署名保留。详见[本版说明和回退方法](发布/16.0.0-r3/README.md)。

## 手机配网

**原来能用网线或 Wi-Fi 访问的网关，升级后通常无需重新配网。** 只有在配网模式下才会看到临时热点。网线接通后可从路由器的设备列表找到网关，直接打开管理页面。

1. 在手机的 Wi-Fi 列表中，连接 `DBS-IOT-` 开头、后面带六位设备尾号和八位随机码的热点。例如 `DBS-IOT-1A2B3C-7A3F92B1`。手机若提示无法上网，请选择「继续连接」。若页面未弹出，在浏览器输入 `http://192.168.4.1/`。
2. 选择家里或门店的 **2.4 GHz** 网络，也可手填名称。输入路由器的 Wi-Fi 密码并点「连接 Wi-Fi」，保持页面打开约 10 秒。
3. 看到「Wi-Fi 连接成功」后，记下管理地址。将手机切回刚选的网络，等网关重启后点「打开网关管理」。若配网页已关闭，在浏览器输入记下的地址即可。若地址发生变化，请查路由器设备列表。

[手机选网示例](info/zb-gw03/setup.png)　·　[配网成功示例](info/zb-gw03/success.png)

若显示「连接未成功」，请检查网络名、密码、信号和路由器自动分配地址功能。若显示「已保存，连接尚未确认」，请等网关重试后查看路由器设备列表。必要时接入网线检查，避免恢复出厂。

### 热点名称会变吗

正常情况下，首次开启配网热点时生成一个 32 位随机数并保存在网关本机。后续启动重复使用，普通升级保留该值。清空设备存储或存储异常时，名称有可能改变。随机码用来区分同尾号的网关，不是密码，也不能保证绝对不重名。它只用于临时配网热点，MQTT 设备主题仍保留六位尾号。多台网关接入同一服务器前请确认设备主题与客户端标识各自唯一。

本版保留 [r2 的蓝色离线界面、国内授时与配网优化](发布/16.0.0-r2/README.md)以及 [r1 的门锁上报和串口处理](发布/16.0.0-r1/README.md)。没有更改 Zigbee 配对、信道或门锁动作。

## 安装前确认

| 项目 | 本版本适用范围 |
| --- | --- |
| 硬件 | 易微联 ZB-GW03，按 [V1.2 引脚模板](https://templates.blakadder.com/ewelink_ZB-GW03.html) 构建，ESP32，4 MB 闪存 |
| 有线网络 | LAN8720，PHY 地址 1，GPIO17 输出参考时钟 |
| Zigbee | EFR32MG21，EZSP 协议 8，115200 波特，使用原生 Zigbee2Tasmota |
| 安装范围 | 只更新 ESP32 主控，包内没有 Zigbee 无线芯片固件 |

**已装 Tasmota 的用户请先打开「信息」页。** 对照本版布局，查看 Flash 大小 4096 KB、safeboot 832 KB、app0 2880 KB、fs 320 KB。星号标记当前启动分区，正常运行时通常是 app0。网页升级不会更新分区表和已有的 [SafeBoot](https://tasmota.github.io/docs/Safeboot/)。旧版软件或自定义分区的显示可能不同。信息缺失、板型不明或使用串口转发时，先核实兼容性，避免直接刷写。电源规格和网口速率无法单独确定板型。

## 网页升级

1. 先在备用网关验证。进入「设置 → 备份配置」，确认下载并妥善保管 .dmp 文件。另存 Zigbee 设备资料、网络备份和当前可用固件。普通配置备份不能代替完整的 Zigbee 网络备份。
2. 打开「固件升级 → 通过文件升级」，选择 **`tasmota32-zb-gw03-cn-16.0.0-r3.bin`**。请勿上传 ZIP 压缩包或 `.factory.bin` 文件。
3. 只点一次「开始升级」，保持网页打开、供电和网络稳定。使用 v16 单应用分区时，浏览器会在切换到 SafeBoot 后自动继续上传。不要刷新、关闭网页或重复提交。如果一直停在 SafeBoot 或提示失败，请保留画面并停止操作。
4. 重启后检查版本、网口、MQTT 连接以及原有设备列表，确认能收到新上报。异常时先停止后续操作，保留现场配置。

默认模板只在初始化设置时生效。正常升级沿用已保存的配置。避免为启用模板而恢复出厂、修改 Zigbee 信道或重新配对。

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

本次 r3 在同一目录连续构建两次，以第二次的应用镜像发布。首次构建与复编的依赖列表可能不同。需要对照本版时，请核对日志中的 `esp-nimble-cpp @ 2.3.3` 及应用大小。

若构建脚本提示缺少 `colorama`，请使用 PlatformIO 核心目录内 `penv` 的 Python 安装 `colorama==0.4.6` 后重试。

构建输出位于 `build_output/firmware/`。开发者可在仓库根目录执行以下命令，运行门锁、串口、设备命名和热点回归并核对应用镜像。回归需要支持 C++17 的主机编译器。

```sh
python tools/zb-gw03/verify.py .
python tools/zb-gw03/verify_topics.py .
python tools/zb-gw03/verify_setup.py .
python tools/zb-gw03/package.py
```

发布脚本从官方版本头与 `ZB_GW03_REVISION` 生成目录和文件名，校验应用分区、镜像、内嵌样式与已知外部依赖，拒绝覆盖内容不同的同名发布文件。重新发布前在[板级配置](tasmota/include/tasmota_configurations_ESP32.h)中递增修订号并重新编译。原始构建文件如下。

| 产物 | 用途 |
| --- | --- |
| `tasmota32-zb-gw03-cn.bin` | 已有兼容 Tasmota 的网页文件升级 |
| `tasmota32-zb-gw03-cn.factory.bin` | 空板或维修用的完整镜像，从 0x0 写入，可能覆盖原有分区和数据 |

本项目保留 [Tasmota v16.0.0](https://github.com/arendst/Tasmota/releases/tag/v16.0.0) 的原始标签。定制构建位于 `master` 分支，使用独立的 [PlatformIO 环境](platformio_tasmota_env32.ini) 和 [ESP32 板级配置](tasmota/include/tasmota_configurations_ESP32.h)。其他目标沿用上游设置。

[上游中文说明](info/zb-gw03/Tasmota.zh-CN.md) · [Zigbee 使用文档](https://tasmota.github.io/docs/Zigbee/) · [升级说明](https://tasmota.github.io/docs/Upgrading/) · [GPL-3.0-only](LICENSE.txt)
