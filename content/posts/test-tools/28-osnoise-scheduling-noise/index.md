---
title: "osnoise：调度噪声直方图与干扰来源"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "osnoise-scheduling-noise"
weight: 57
description: "用 OSNOISE 分析 CPU 非自愿噪声的持续时间和类型。"
summary: "用 OSNOISE 分析 CPU 非自愿噪声的持续时间和类型。"
tags: ["OSNOISE","调度噪声"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 采集限定 CPU 和窗口

先用 `rtla osnoise top --help` 核对选项，并在测试设备上仅选定负责实时任务的 CPU。例如：

```sh
sudo rtla osnoise top -c 2 -d 60s -q
sudo rtla osnoise hist -c 2 -d 60s
```

osnoise tracer 依靠内核跟踪设施分析噪声。可用功能取决于内核配置与 tracefs。记录每个观测窗口、CPU、优先级和直方图区间。[内核 osnoise top 手册](https://docs.kernel.org/tools/rtla/rtla-osnoise-top.html) · [osnoise hist 手册](https://docs.kernel.org/tools/rtla/rtla-osnoise-hist.html)

## 区分噪声来源

OSNOISE 用于分析线程、硬中断、软中断和其他执行对 CPU 的干扰。把高噪声窗口与业务周期超限对齐，观察最差样本时段的来源计数。用户指定的工作负载越重、采集配置越复杂，越需要检查测量自身影响。

## 换一个条件再跑

可以在隔离测试环境比较默认配置和受控 CPU/IRQ 亲和设置，但应先记录原值并在同等负载复测。观察到 IRQ 数量变化，并不能单独证明 IRQ 导致周期抖动；需要用追踪时序或外部测点关联具体尖峰。

## 这 60 秒里，CPU 2 有多少被噪声打断

先空载看一次，再重跑会出现抖动的网络或 I/O 负载。

上游文档一轮 60 秒的演示结果中，CPU 2 的统计 runtime 为 53,100,000 μs，noise 为 290,842 μs，CPU available 为 99.45227%，最大 noise 窗口 6,582 μs，max single 39 μs。来源是 Linux rtla 手册样例，不是本板数据。`Noise` 是测量线程观测到的 OS 噪声时间，单看总量无法定位来源；同时看表中的 HW、IRQ、Softirq、Thread 列及 histogram。记录本板时把运行参数和目标 CPU 一起保存。[rtla osnoise-top 上游示例](https://docs.kernel.org/tools/rtla/rtla-osnoise-top.html)

[返回测试工具选型总览](../test-tools-overview/)
