---
title: "ethtool：以太网链路与驱动计数"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ethtool-guide"
weight: 31
description: "核对协商速率、双工、驱动、卸载功能和网卡计数变化。"
summary: "核对协商速率、双工、驱动、卸载功能和网卡计数变化。"
tags: ["网卡","链路诊断"]
categories: ["Linux","通信"]
toc: true
---

## 网口掉速时先抄这几项

链路反复断开、千兆只协商到百兆、传输过程中丢包或板卡吞吐异常时，从承载业务的实体网口采集链路状态和计数。下文以 `eth0` 为例，先用 `ip -br link` 确认名称。

## 读取协商、驱动与计数

```sh
ethtool eth0
ethtool -i eth0
ethtool -k eth0
ethtool -S eth0
ethtool -T eth0
```

先核对 `Link detected`、`Speed`、`Duplex` 和自动协商，再记录驱动与固件版本。`-k` 查看卸载功能，`-T` 显示时间戳能力和 PHC 信息。支持的查询随网卡和驱动而异。

## 计数器从哪一轮开始涨

固定传输窗口，在开始与结束各采一次 `ethtool -S`，按同一计数器求差。CRC 错误增长时检查链路两侧、电缆和布线。接收丢弃、FIFO 或队列相关计数增长时，再结合 CPU 负载与驱动对各字段的定义。驱动统计和 Linux 通用接口统计的范围可能不同。[Linux 接口统计文档](https://docs.kernel.org/networking/statistics.html)

记录卸载配置后再解释主机抓包。发送包在网卡补写校验和之前被捕获时，抓包软件可能显示校验和异常。需要确认线上帧形态时，在对端或受控镜像口交叉采样。

## 抓一轮错误计数

跑 10 分钟可重复的业务流量，开始与结束各抄一份：

```sh
ethtool eth0
ip -s link show dev eth0
ethtool -S eth0 | grep -Ei 'crc|drop|error|timeout'
```

演示记录：开始时 CRC 12、RX drop 4，10 分钟后 CRC 12、RX drop 4。累计数非零只能说明设备曾经出错，这 10 分钟没有继续增加才说明这轮没有看到新错误。接下来换线或换端口复测，并确认正在看的端口名与驱动统计项对应。

[返回测试工具选型总览](../test-tools-overview/)
