# 易微联 ZB-GW03 固件发布

| 版本 | 通用网页升级包 | 文件大小 | 说明 |
| --- | --- | --- | --- |
| 16.0.0-r12 | [下载 .bin](16.0.0-r12/tasmota32-zb-gw03-cn-16.0.0-r12.bin) | 1,773,296 字节 | [兼容性、改动与校验值](16.0.0-r12/README.md) |
| 16.0.0-r11 | [下载 .bin](16.0.0-r11/tasmota32-zb-gw03-cn-16.0.0-r11.bin) | 1,770,768 字节 | [兼容性、改动与校验值](16.0.0-r11/README.md) |
| 16.0.0-r3 | [下载 .bin](16.0.0-r3/tasmota32-zb-gw03-cn-16.0.0-r3.bin) | 1,711,632 字节 | [兼容性、改动与校验值](16.0.0-r3/README.md) |
| 16.0.0-r2 | [下载 .bin](16.0.0-r2/tasmota32-zb-gw03-cn-16.0.0-r2.bin) | 1,710,576 字节 | [兼容性、改动与校验值](16.0.0-r2/README.md) |
| 16.0.0-r1 | [下载 .bin](16.0.0-r1/tasmota32-zb-gw03-cn-16.0.0-r1.bin) | 1,705,728 字节 | [兼容性、改动与校验值](16.0.0-r1/README.md) |

### r12 专用包

[下载 AES-256 加密 ZIP](16.0.0-r12/tasmota32-zb-gw03-cn-16.0.0-r12-private.bin.zip) · [解压和升级说明](16.0.0-r12/README.md#专用升级包)

仅供持有独立解压密码的用户使用。先解压，再上传其中的 .bin 文件。其他用户请下载上表中的通用包。

### 历史版本

r4 至 r10 尚缺逐版可核对的源码快照，本仓库暂不提供这些旧版的二进制下载。

**从 r6 或更早版本升级到 r7 及以上会迁移旧 MQTT 默认值，请先阅读[切换说明](../README.md#设备名称和-mqtt-主题)。**

仅发布经过文件校验的 ESP32 应用镜像。下载时点文件页的「下载」或「原始文件」，保留 .bin 后缀。网页升级只接受解压后的应用镜像，请勿上传 ZIP、完整维修镜像或协调器固件。

**升级前先看 [硬件和分区要求](../README.md#安装前确认)。** 当前版本经过编译和离线验证，未经过现场网关与门锁验收。请先在备用机验证。

[r12 源码](https://github.com/dabashanwangluo/tasmota/tree/v16.0.0-r12) · [r11 源码](https://github.com/dabashanwangluo/tasmota/tree/v16.0.0-r11) · [r3 源码](https://github.com/dabashanwangluo/tasmota/tree/b0cada1f1d68f76649c4208925924f4f3013ead2) · [r2 源码](https://github.com/dabashanwangluo/tasmota/tree/7db395387a5e191e643a2a3d6fc66a99ac578fd3) · [r1 源码](https://github.com/dabashanwangluo/tasmota/tree/7b3803cc7012d6f60b7e81b10e14cccf510c3225) · [开源协议](../LICENSE.txt)

版本号沿用上游 Tasmota 版本，并在末尾追加本项目修订号。更新到新的上游版本时，修订号从 r1 开始。同一版本目录保留原文件。

[返回项目首页](../README.md)
