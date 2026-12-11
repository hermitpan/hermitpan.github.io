---
title: "journalctl：服务失败与启动时间线"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "journalctl-service-logs"
weight: 42
description: "按启动、服务和故障窗口检索 systemd 日志。"
summary: "按启动、服务和故障窗口检索 systemd 日志。"
tags: ["systemd","日志"]
categories: ["Linux"]
toc: true
---

## 按启动和服务筛选

以下服务名是示例，换成台架上的真实单元。`-b` 限定当前启动，`-b -1` 查看上一轮启动，前提是日志仍保留。

```sh
journalctl --list-boots
journalctl -b -u controller.service -o short-monotonic
journalctl -b -1 -u controller.service
journalctl -b -u controller.service --since '5 minutes ago' -o short-iso-precise
```

## 从首次异常向前查找

先找到服务退出、重启或超时，再扩大前后的时间窗口。如故障跨内核和应用，在同一启动内用单调时间核对 `journalctl -k -b` 与服务日志。跨设备比较时保存带日期、时区的信息。[systemd journalctl 手册](https://www.freedesktop.org/software/systemd/man/latest/journalctl.html)

## 保存能复查的日志

把启动 ID、服务名、软件版本和测试编号写进结果。权限、日志速率限制、持久化和轮转会影响可见记录。需要跨启动留证据时先验证重启后还能查到上一轮。

## 服务反复重启先按本次启动筛

先看失败的 service 状态和当前启动日志：

```sh
systemctl status my-service --no-pager
journalctl -b -u my-service -o short-monotonic --no-pager
```

演示时间线在启动后 1.204 s 报配置文件打不开，1.209 s 服务退出。记下 monotonic 时间、PID 和错误码，再对照依赖服务是否更晚才启动。`-b -1` 可以回看上一次开机；先确认系统是否持久化 journal。贴记录给别人前遮掉设备序号、令牌和用户目录。

[返回测试工具选型总览](../test-tools-overview/)
