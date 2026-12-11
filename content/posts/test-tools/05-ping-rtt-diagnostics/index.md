---
title: "ping：ICMP 往返时间与丢包"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ping-rtt-diagnostics"
weight: 34
description: "用 ICMP 检查测试对端可达性、往返时间和丢包分布。"
summary: "用 ICMP 检查测试对端可达性、往返时间和丢包分布。"
tags: ["ICMP","RTT"]
categories: ["Linux","通信"]
toc: true
---

## 选对测点

板卡联调时可以分别测回环、同网段对端和项目网关。把 `192.0.2.10` 替换为测试网络中你管理的设备地址。

```sh
ping -n -c 5 127.0.0.1
ping -n -D -c 20 -i 0.2 192.0.2.10
```

`-D` 在输出中打印时间戳，便于和板卡日志对齐。`-i` 设置探测间隔，部分系统会限制普通用户的最小间隔。[iputils 手册源码](https://github.com/iputils/iputils/blob/master/doc/ping.xml)

## 解读 RTT 与超时

报告样本数、丢包率、最小、平均和最大 RTT。iputils 汇总中的 `mdev` 描述 RTT 离散程度，控制任务的周期抖动应在实际任务或输出端采集。ICMP 可能受到对端限速或排队影响，业务异常还需核对对应 TCP 或 UDP 流。

## 复现偶发超时

分别采集空闲和业务负载下的 RTT，保持源接口和目的地址一致。故障涉及特定发送方向时，交换测量端分别运行，记录异常同时段的接口计数、CPU 和网卡中断。

## 先留一个本机基线

2026 年 12 月 11 日，在 Windows 开发机运行 `ping.exe -4 -n 12 127.0.0.1`，发了 12 个 IPv4 回环包，收到 12、丢失 0，往返最小/最大/平均都显示 0 ms。这个数受 Windows 命令的毫秒显示精度影响，只能说明本机回环可达，不能拿来当板间网络延迟。

到板间复测时用相同包长各跑 100 次，记录 `min/avg/max/mdev` 和丢包，并同时保存接口计数。注意普通 `ping` 的 `mdev` 是偏差统计，不是 P99；要估 P99 应保留每包输出另行计算。

[返回测试工具选型总览](../test-tools-overview/)
