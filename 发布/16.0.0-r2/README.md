# ZB-GW03 16.0.0-r2

2026-12-13　·　基于 [Tasmota 16.0.0 Theo](https://github.com/arendst/Tasmota/releases/tag/v16.0.0)　·　已编译，待实机验证

[网页升级包](tasmota32-zb-gw03-cn-16.0.0-r2.bin)　·　[SHA-256 校验文件](SHA256SUMS.txt)　·　[安装指南](../../README.md#网页升级)

## 设备和空间

适用 ZB-GW03 V1.2，ESP32 4 MB，LAN8720 和 EFR32MG21，EZSP 协议 8。仅适用于原生 Zigbee2Tasmota。请在设备「信息」页确认分区，先备份配置与 Zigbee 网络。

| 项目 | 大小 |
| --- | ---: |
| 应用分区 app0 | 2,949,120 字节（2880 KiB） |
| 预留给升级流程 | 4,096 字节 |
| 按本版升级逻辑计算的文件上限 | 2,945,024 字节 |
| 本次网页升级文件 | 1,710,576 字节 |
| 扣除预留和升级文件后的剩余空间 | 1,234,448 字节（1205.5 KiB） |

上限按本版 [HandleUploadLoop](../../tasmota/tasmota_xdrv_driver/xdrv_01_9_webserver.ino) 和 [分区表](../../partitions/esp32_partition_app2880k_fs320k.csv) 核算。原机旧版、双应用或自定义分区需另行核对，仅凭闪存总大小无法确认能否升级。普通网页升级不会替换分区表、已有 SafeBoot 或 Zigbee 无线固件。

文件 SHA-256

```text
04843599115f2d9a4e4021d34e36a2c9196ab172ad5eb95915b83efcc04954d1
```

## 手机配网与管理

[三步操作指南](../../README.md#手机配网)　·　[选网示例](../../info/zb-gw03/setup.png)　·　[成功页示例](../../info/zb-gw03/success.png)

- 配网模式下的临时热点名为 `DBS-IOT-` 加六位大写十六进制芯片标识。无需改路由器名称。正常升级不会要求重新配网。
- 默认显示至多三个不同名称。展开查看同名接入点。扫描失败或等待超过约 8 秒时保留手动输入，失败后等页面回访再扫描。配网与日常 Wi-Fi 表单使用 POST 提交，避免把参数放入地址栏。请在可信环境中配网。
- 同一轮重复提交不会重新启动试连。更换网络名称后清除上次的超时标记。连接失败后请重新核对输入，不保证重启能自动恢复旧设置。连续两次同名网络无响应时沿用上游保存再重试流程，页面明确提示连接尚未确认。
- 成功页显示网关获得的无线地址，排除临时热点自身的地址。手机切回局域网后再点击管理按钮，避免自动跳转过早。若手机提前关闭页面，已确认成功的网页配网仍处于管理模式且未在升级时，约 30 秒后安排重启。
- 首页、设置与向导支持浅色和深色蓝色主题，无外部字体、图标和脚本依赖。保留 [r1 上报合并和串口缓冲优化](../16.0.0-r1/README.md)。

## 大陆版默认参数

| 项目 | 出厂或新初始化 | 已有网关正常升级 |
| --- | --- | --- |
| 时间 | UTC+8，不使用夏令时 | 保留已保存的时区 |
| NTP | `ntp.aliyun.com`、`ntp.tencent.com`、`ntp1.aliyun.com` | 保留原有 NTP 设置与失败回退机制 |
| 2.4 GHz | Wi-Fi 启动后，检测到驱动默认的 01 自动区域、1–11 信道时，尝试设为 CN 自动模式 | 同样检查，不覆盖其他明确区域，不锁定信道或发射功率 |
| Zigbee | 沿用原生 Zigbee2Tasmota | 不主动更改信道或网络密钥，不增加开锁重试 |

CN 区域按 1–13 信道配置，实际扫描和关联仍受驱动及路由器区域信息影响。参考[乐鑫 Wi-Fi 常见问题](https://docs.espressif.com/projects/esp-faq/zh_CN/latest/software-framework/wifi.html)和[驱动接口](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32/api-reference/network/esp_wifi.html)。授时地址见[阿里云](https://help.aliyun.com/zh/ecs/user-guide/alibaba-cloud-ntp-server/)和[腾讯云](https://cloud.tencent.com/document/product/213/30392)。

## 验证范围

已检查 ESP32 应用、SafeBoot、合并镜像、分区和 SHA-256，核对内置样式、配网引导和固件版本。主机回归覆盖 IPv4 与 IPv6 分支、5,460 组 Wi-Fi 列表组合、试连状态及[门锁和串口逻辑](../../tools/zb-gw03/README.md)。浏览器使用模拟数据离线检查明暗布局与表单。

尚未在实机验证热点、信道 12/13、路由器分配地址、授时、升级和原有配对保留。请先用备用机测试，建议对照两把门锁观察 48–72 小时，核对漏报、顺序和断网恢复。遇到升级异常，请保留报错，避免重置或重新配对。
