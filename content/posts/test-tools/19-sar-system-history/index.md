---
title: "sar：按时间回看系统资源"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "sar-system-history"
weight: 48
description: "使用 sysstat 归档回看 CPU、内存、设备和网络趋势。"
summary: "使用 sysstat 归档回看 CPU、内存、设备和网络趋势。"
tags: ["sysstat","历史监测"]
categories: ["Linux"]
toc: true
---

## 实时采样和归档

sar 的历史数据依赖 sysstat 已配置采集。下例跨两台系统时要分别检查包版本和归档位置。

```sh
sar -u ALL 1 10
sar -q 1 10
sar -n DEV,EDEV 1 10
sar -o test-window.sa -u 1 30
sar -f test-window.sa
```

`-q` 提供队列相关统计，`-n DEV,EDEV` 查看接口流量和错误。`-o` 保存二进制采样，`-f` 读回归档。[sysstat 的 sar 手册](https://github.com/sysstat/sysstat/blob/master/man/sar.in)

## 回看历史时对齐窗口

记录测试发生的时区和时间范围。在同一故障窗口比较 CPU、负载、存储与网络，关注指标变化的先后顺序。采样服务的间隔较大时，补做短周期实验定位瞬时异常。

## 做版本趋势回归

把相同时间尺度和负载的结果并排比较。记录采集缺口、启动重置、接口改名和设备替换，避免将计数中断当成性能变化。

## 日志已经过去了，用 sar 回到那一分钟

系统需预先启用 sysstat 定时采集。用归档文件回看目标日，再检查`日期对应设备的实际文件名`：

```sh
sar -u -f /var/log/sysstat/sa11 -s 14:00:00 -e 14:10:00
sar -n DEV -f /var/log/sysstat/sa11 -s 14:00:00 -e 14:10:00
```

演示记录里 14:03 到 14:06 的 CPU idle 降到 8%，同分钟网卡发包上升到 92 Mbit/s。用对应的日志时间确认二者同窗，再对齐服务日志。安装或不同发行版的归档路径可能不同，用 `sadf -d` 导出 CSV 前检查采样间隔；若事发前没开采集，sar 不会补出历史数据。

[返回测试工具选型总览](../test-tools-overview/)
