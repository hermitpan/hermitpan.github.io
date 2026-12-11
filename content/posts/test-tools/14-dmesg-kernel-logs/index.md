---
title: "dmesg：内核环形缓冲区与驱动日志"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "dmesg-kernel-logs"
weight: 43
description: "从设备枚举、驱动探测和内核错误中提取复现证据。"
summary: "从设备枚举、驱动探测和内核错误中提取复现证据。"
tags: ["内核日志","驱动"]
categories: ["Linux"]
toc: true
---

## 读取当前内核日志

```sh
dmesg --color=never
dmesg --level=emerg,alert,crit,err,warn
dmesg --follow
```

`--follow` 适合在可控板卡上观察重新插拔或设备重新枚举。如果权限策略限制读取，使用已授权的控制台或系统日志。BusyBox 等实现的选项与 util-linux 有差异。[util-linux 手册源码](https://github.com/util-linux/util-linux/blob/master/sys-utils/dmesg.1.adoc)

## 把告警放回上下文

定位最早出现的 probe 失败、链路变化或 reset。记录前后信息、驱动版本、设备实例和资源依赖。反复出现相同后续错误时，保留第一次失败附近的日志。

## 选择时间基准

默认启动相对时间适合对齐同一台设备的重现步骤。转换到墙钟可能受休眠或系统时间调整影响。环形缓冲区会覆盖早期日志，现场出现重启时应另外保留串口输出或持久化的内核日志。

## 网卡偶发断流，看驱动有没有重置

复现前记录 `dmesg -T`，复现后看增量；生产板优先用只读查询：

```sh
dmesg --ctime | tail -n 200
ip -s link show dev eth0
```

演示日志先报链路降为 100 Mbit/s，随后两次 PHY reset。把时间戳与对端交换机端口计数、`ethtool -S eth0` 对齐，再决定是否换线和复测。内核时间和墙钟时间可能因时钟同步而有偏差。

[返回测试工具选型总览](../test-tools-overview/)
