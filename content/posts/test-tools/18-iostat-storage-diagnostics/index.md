---
title: "iostat：块设备吞吐、队列与等待"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "iostat-storage-diagnostics"
weight: 47
description: "用设备吞吐、await 和队列长度解释块 I/O 抖动。"
summary: "用设备吞吐、await 和队列长度解释块 I/O 抖动。"
tags: ["sysstat","存储"]
categories: ["Linux"]
toc: true
---

## 获取设备粒度的采样

```sh
iostat -x -y 1 10
```

`-x` 启用扩展统计，`-y` 省略启动以来的首份报告。按设备看读写速率、`r_await`、`w_await`、平均队列长度和 `%util`。用 `lsblk` 核对逻辑设备、实际介质与挂载位置。

## 解释等待和繁忙比例

`await` 包括排队和处理请求的平均时间，短时尾延迟需独立采集。`%util` 描述设备有请求在服务的时间比例，现代并行设备需要结合队列深度、延迟和设备能力判断饱和程度。[sysstat 的 iostat 手册](https://github.com/sysstat/sysstat/blob/master/man/iostat.in)

## 对齐应用和设备采样

应用写入可能经过页缓存，回写随后出现在设备层。对齐写入速率、同步时刻和回写窗口。在设备映射、加密或 RAID 堆叠场景中按层对照计数，报表中标清设备名和测点。

## 延迟尖峰时对照块设备队列

测试前后运行同样的窗口，先用 `iostat -xz 1 10` 看 `await`、`aqu-sz`、`r/s`、`w/s` 和利用率。设备名和挂载点先用 `lsblk` 核实。

演示采样中写入期间 `await` 从 4 ms 升到 87 ms，`aqu-sz` 从 0.2 升到 8.1。这表明请求排队和等待增加，接下来检查文件系统、闪存 GC 和写放大。`%util` 对多队列设备不应单独当作性能上限。

[返回测试工具选型总览](../test-tools-overview/)
