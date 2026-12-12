<p align="center">
  <img src="tools/logo/TASMOTA_Symbol_Vector.svg" alt="Tasmota" width="64">
</p>

<h1 align="center">易微联 ZB-GW03 · 中文网关固件</h1>

<p align="center">Tasmota 16.0.0-r1　·　Zigbee2Tasmota　·　10/100M 以太网　·　MQTT</p>

<p align="center">
  <a href="发布/README.md">固件下载</a>　·
  <a href="#安装前确认">兼容性</a>　·
  <a href="#网页升级">网页升级</a>　·
  <a href="#自行编译">自行编译</a>　·
  <a href="info/zb-gw03/Tasmota.zh-CN.md">Tasmota 中文说明</a>
</p>

面向已使用 Tasmota 的易微联 ZB-GW03。通过局域网查看设备、电量、信号与最近上报时间，按节点查看 Zigbee 拓扑。管理页的脚本、图标与样式随固件提供，不依赖外部 CDN。

**[查看 16.0.0-r1 发布说明和升级包](发布/16.0.0-r1/README.md)**　·　[全部版本](发布/README.md)

## 界面预览

![网关首页，模拟设备数据](info/zb-gw03/desktop.png)

[手机浅色预览](info/zb-gw03/preview-light.png)　·　[手机深色预览](info/zb-gw03/preview-dark.png)

页面跟随系统深浅色偏好。图中设备名称和数值均为模拟数据。管理页显示的最近上报时间不代表休眠设备已离线。

## 本次改动

- 标准门锁和门状态上报在短时重复时保留首次发布期限，避免同设备后续报告持续推迟发布。
- 扩大 EZSP 串口接收队列并修正计时回绕。保留单帧限制，未新增门锁动作重试。
- 拓扑图使用本地 SVG 渲染，支持邻居筛选。停用依赖外部资源的 GPIO Viewer。

已完成编译、离线回归和镜像检查。实际门锁的响应、配对保留及断线恢复仍需实机验证。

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
2. 打开「固件升级 → 通过文件升级」，选择 **`tasmota32-zb-gw03-cn-16.0.0-r1.bin`**。请勿上传 ZIP 压缩包或 `.factory.bin` 文件。
3. 只点一次「开始升级」，保持网页打开、供电和网络稳定。使用 v16 单应用分区时，浏览器会在切换到 SafeBoot 后自动继续上传。不要刷新、关闭网页或重复提交。如果一直停在 SafeBoot 或提示失败，请保留画面并停止操作。
4. 重启后检查版本、网口、MQTT 连接以及原有设备列表，确认能收到新上报。异常时先停止后续操作，保留现场配置。

默认模板只在初始化设置时生效。正常升级沿用已保存的配置。避免为启用模板而恢复出厂、修改 Zigbee 信道或重新配对。

## 自行编译

为保证完整镜像版本一致，构建前将[同版 SafeBoot](https://ota.tasmota.com/tasmota32/release-16.0.0/tasmota32-safeboot.bin) 保存为 `variants/tasmota/tasmota32-safeboot.bin`，或先构建 `tasmota32-safeboot`。

使用 Python 3.12 虚拟环境，在仓库根目录执行以下命令。

```sh
python -m pip install pioarduino==6.2.0 colorama==0.4.6 littlefs-python==0.19.2
pio run -e tasmota32-zb-gw03-cn
```

若构建脚本提示缺少 `colorama`，请使用 PlatformIO 核心目录内 `penv` 的 Python 安装 `colorama==0.4.6` 后重试。

构建输出位于 `build_output/firmware/`。开发者可在仓库根目录执行以下命令，运行上报和串口回归并核对应用镜像。回归需要支持 C++17 的主机编译器。

```sh
python tools/zb-gw03/verify.py .
python tools/zb-gw03/package.py
```

发布脚本从官方版本头与 `ZB_GW03_REVISION` 生成目录和文件名，校验应用分区、镜像、内嵌样式与已知外部依赖，拒绝覆盖内容不同的同名发布文件。重新发布前在[板级配置](tasmota/include/tasmota_configurations_ESP32.h)中递增修订号并重新编译。原始构建文件如下。

| 产物 | 用途 |
| --- | --- |
| `tasmota32-zb-gw03-cn.bin` | 已有兼容 Tasmota 的网页文件升级 |
| `tasmota32-zb-gw03-cn.factory.bin` | 空板或维修用的完整镜像，从 0x0 写入，可能覆盖原有分区和数据 |

本项目保留 [Tasmota v16.0.0](https://github.com/arendst/Tasmota/releases/tag/v16.0.0) 的原始标签。定制构建位于 `master` 分支，使用独立的 [PlatformIO 环境](platformio_tasmota_env32.ini) 和 [ESP32 板级配置](tasmota/include/tasmota_configurations_ESP32.h)。其他目标沿用上游设置。

[上游中文说明](info/zb-gw03/Tasmota.zh-CN.md) · [Zigbee 使用文档](https://tasmota.github.io/docs/Zigbee/) · [升级说明](https://tasmota.github.io/docs/Upgrading/) · [GPL-3.0-only](LICENSE.txt)
