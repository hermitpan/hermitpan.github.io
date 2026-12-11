---
title: "libgpiod：在 Linux 用户态记 GPIO 边沿"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "libgpiod-gpio-edge-events"
weight: 68
description: "用 libgpiod v2 查引脚占用、监控边沿和验证输入脉冲。"
summary: "用 libgpiod v2 查引脚占用、监控边沿和验证输入脉冲。"
tags: ["GPIO","输入捕获","libgpiod","边沿"]
categories: ["MCU","通信","嵌入式系统"]
toc: true
---

## 先认 gpiochip 和 line offset

GPIO 字符设备适合确认应用有没有收到输入、边沿极性是否正确。先用 `gpiodetect` 和 `gpioinfo -c gpiochip0` 对照设备树和板图。`5` 指这个 chip 内的 line offset，不是连接器脚号。确认它是可以作为输入监视的测试脚，没有正被内核驱动占用。下面以 libgpiod v2 的 CLI 为例，v1 语法不同。

```sh
gpiodetect
gpioinfo -c gpiochip0
gpiomon -c gpiochip0 -E monotonic -e both -n 4 5
```

用台架信号源打两个低压脉冲，记 `rising` 和 `falling` 对应的单调时钟时间戳。`-n 4` 在收到 4 个事件后结束。线没变化或只关心上升沿时，先确认物理极性。若看见权限错误，检查设备组授权和 line 占用。[libgpiod GPIO 工具文档](https://libgpiod.readthedocs.io/en/master/gpio_tools.html)

## 看一条脉冲，先算同一次采集的差值

演示记录中，上升沿 103.000000000 s、下降沿 103.000500000 s，再次上升 103.001000000 s。高电平约 500 μs，周期约 1 ms。内核事件时间戳和用户态收到事件的时刻有区别。验收输入到响应的物理延迟时，把输入和任务输出接同一台仪器，再跑一次 [板级边沿测试](../periodic-jitter-measurement/)。

[返回测试工具选型总览](../test-tools-overview/)
