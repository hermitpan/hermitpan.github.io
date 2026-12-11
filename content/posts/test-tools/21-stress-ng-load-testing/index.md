---
title: "stress-ng：受控背景负载与稳定性复现"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "stress-ng-load-testing"
weight: 50
description: "生成限定规模的 CPU 或内存负载，为实时和系统回归提供对照工况。"
summary: "生成限定规模的 CPU 或内存负载，为实时和系统回归提供对照工况。"
tags: ["压力测试","负载复现"]
categories: ["Linux"]
toc: true
---

## 从短时单类压力开始

在独立测试设备上运行。先核对内存和温度，再决定 worker 数与时间。示例将观测工况限制在 20 秒。

```sh
stress-ng --cpu 2 --timeout 20s --metrics-brief
stress-ng --vm 1 --vm-bytes 64M --timeout 20s --metrics-brief
```

## 监控工况是否达到预期

同时记录温度、频率、内存压力、业务响应和错误日志。`bogo ops` 与 stressor 和工具版本绑定，跨设备比较需要固定版本、模式和方法。测业务吞吐或周期延迟时保留业务自己的指标。[stress-ng 上游文档](https://github.com/ColinIanKing/stress-ng)

## 用于实时回归

先采空载，再叠加单一压力，最后复现实际混合负载。需要研究 CPU 迁移时，用明确的 CPU 集合运行负载并记录同核或异核配置。出现超温、内存不足或持续异常时结束运行，记录触发窗口。

## 用小负载复现，再逐渐加压

先在台架板运行两个 CPU worker 60 秒，另一个终端采集 `vmstat 1`、`pidstat -u 1`、温度和频率。worker 数量从 1 开始，确认风道和温度余量后再增加。

```sh
stress-ng --cpu 2 --timeout 60s --metrics-brief
```

演示记录：四核板同时加网卡流量时，空闲轮的 唤醒延迟 P99 为 12 μs，压力轮升到 84 μs；最高温从 58°C 到 76°C。这个数字是说明记录方式的演示值。板上测试应附 CPU 频率、节流标志、RT 优先级和实际温度曲线；刚好与满载同一秒出现的尖峰，再用 [rtla](../rtla-osnoise-timerlat/) 留跟踪。

[返回测试工具选型总览](../test-tools-overview/)
