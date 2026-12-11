---
title: "iperf3：吞吐、反向流量与 UDP 丢包"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "iperf3-throughput-testing"
weight: 37
description: "在自有测试两端测 TCP 吞吐与 UDP 丢包，核对带宽和测试方向。"
summary: "在自有测试两端测 TCP 吞吐与 UDP 丢包，核对带宽和测试方向。"
tags: ["带宽","UDP","TCP"]
categories: ["Linux","通信"]
toc: true
---

## 先把链路条件固定

在受控测试网中的对端启动 `iperf3 -s`。以下地址是占位值，改成测试服务器地址。测试前记录网卡协商速率和两端 CPU 使用率。

```sh
iperf3 -c 192.0.2.10 -t 30 -J > iperf-forward.json
```

## 比较正向、反向和协议

默认 TCP 数据由客户端到服务器，`-R` 反转数据方向。对 TCP 保存发送端和接收端结果、重传及并行流数。UDP 从低发送速率开始，记录预设速率、接收速率、丢包和工具报告的抖动。`-J` 输出 JSON，可用于回归对比。[iperf3 命令手册](https://software.es.net/iperf/invoking.html)

## 找到板卡瓶颈

单方向吞吐偏低时对比该方向的网卡队列计数、软中断、CPU 核占用和 TCP 重传。带宽测试与实际周期报文共存时，在同一负载窗口另外统计业务尾延迟和周期超限。

## TCP 跑满前，先确认链路和 CPU

两端各一台板或主机，服务端先跑 `iperf3 -s`，客户端固定 30 秒：

```sh
iperf3 -c 192.0.2.10 -t 30 -i 1
iperf3 -c 192.0.2.10 -t 30 -i 1 -R
iperf3 -c 192.0.2.10 -u -b 100M -t 30 -i 1
```

演示记录：TCP 正向 930 Mbit/s，反向 810 Mbit/s。差异先与 CPU 利用率、IRQ 核分布和协商速率对照，别只看平均吞吐。UDP 发 100 Mbit/s 时，若报告丢 2,400 / 250,000 个数据报，丢包率为 0.96%。看 `jitter` 还要说明接收端报告、报文大小和发送目标速率。

[返回测试工具选型总览](../test-tools-overview/)
