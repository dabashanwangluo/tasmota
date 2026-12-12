# ZB-GW03 16.0.0-r3

2026-12-13　·　基于 [Tasmota 16.0.0 Theo](https://github.com/arendst/Tasmota/releases/tag/v16.0.0)　·　已编译，待实机验证

[网页升级包](tasmota32-zb-gw03-cn-16.0.0-r3.bin)　·　[SHA-256 校验文件](SHA256SUMS.txt)　·　[安装指南](../../README.md#网页升级)

## 设备和空间

适用 ZB-GW03 V1.2，ESP32 4 MB，LAN8720 和 EFR32MG21，EZSP 协议 8。仅适用于原生 Zigbee2Tasmota。请在设备「信息」页确认分区，先备份配置与 Zigbee 网络。

| 项目 | 大小 |
| --- | ---: |
| 应用分区 app0 | 2,949,120 字节（2880 KiB） |
| 预留给升级流程 | 4,096 字节 |
| 按本版升级逻辑计算的文件上限 | 2,945,024 字节 |
| 本次网页升级文件 | 1,711,632 字节 |
| 扣除预留和升级文件后的剩余空间 | 1,233,392 字节（1204.5 KiB） |

上限按本版 [HandleUploadLoop](../../tasmota/tasmota_xdrv_driver/xdrv_01_9_webserver.ino) 和 [分区表](../../partitions/esp32_partition_app2880k_fs320k.csv) 核算。原机旧版、双应用或自定义分区需另行核对，仅凭闪存总大小无法确认能否升级。普通网页升级不会替换分区表、已有 SafeBoot 或 Zigbee 无线固件。

文件 SHA-256

```text
b8eb9ca63884ec0bcaed500dc22ecd8a3bdb2d59af700f0983c9a5dcd42bd910
```

## 默认名称

[示例和切换步骤](../../README.md#设备名称和-mqtt-主题)　·　[切换入口预览](../../info/zb-gw03/rename.png)　·　[手机配网](../../README.md#手机配网)

- 新初始化的设备名称和首个昵称为 `dabashan`。设备主题模板改为 `dabashan_%06X`，组主题改为 `dabashans`。组名保留末尾的 s，避免固件的子串判断把单台设备路径误判为组播。
- 保留主机名模板 `%s-%04d`。第一段取展开后的 MQTT 主题，下划线转换成短横线。第二段按原芯片编号低 13 位生成四位十进制后缀。有线主机名再加 `-eth`。保留完整主题模板 `%prefix%/%topic%/`、原客户端标识和发现协议。参见 [Tasmota MQTT 主题结构](https://tasmota.github.io/docs/MQTT/)。
- 正常升级保留原有主题。在「设置 → MQTT 设置」中，满足旧默认组合的设备可主动切换。切换复用原有主题命令，可能更新原遥测路径的保留 LWT 消息，并安排重启。默认主机名也会随之改变。使用设备组或依赖主机名访问的系统请一并核对。
- 配网热点采用 `DBS-IOT-XXXXXX-XXXXXXXX`。前六位是设备标识，后八位为本机生成的随机码，使用 ESP32 [随机数接口](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32/api-reference/system/random.html)并写入[非易失存储](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32/api-reference/storage/nvs_flash.html)。正常重启复用同一个值，不写入常规设置备份。存储不可用时使用硬件标识计算后缀，恢复后可能改变。热点重名概率很低，但无法保证绝对唯一。它不会改变 MQTT 设备尾号。

## 回退主题

仅适用于从旧版默认组合切换的设备。先在平台恢复旧路径订阅和权限，然后在单台网关的本地「控制台」执行下行命令并等待重启。

```text
Backlog0 Topic tasmota_%06X; GroupTopic1 tasmotas
```

再到「信息」页核对主题和主机名，确认平台收到新的状态上报。自定义主题以原有备份为准。仅降级固件不会自动恢复旧主题。更多命令见 [Tasmota 说明](https://tasmota.github.io/docs/Commands/#mqtt)。

## 验证范围

已校验 ESP32 应用、分区表、SafeBoot、合并镜像、版本和内置页面资源。通过[主机回归](../../tools/zb-gw03/README.md)、20 项热点场景和 336 组模拟浏览器检查。界面截图为示例。未连接实际设备或 MQTT 服务器，实际广播、订阅权限、配对保留与门锁长期稳定性仍需验证。请先使用备用机，避免恢复出厂或重新配对。
