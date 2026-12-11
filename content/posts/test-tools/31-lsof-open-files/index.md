---
title: "lsof：进程文件、设备节点与套接字"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "lsof-open-files"
weight: 60
description: "用进程号核对打开的日志、设备节点和文件系统对象。"
summary: "用进程号核对打开的日志、设备节点和文件系统对象。"
tags: ["文件描述符","进程诊断"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 检查进程打开的对象

```sh
lsof -p 1234
lsof /dev/ttyUSB0
lsof -nP -iTCP:8080 -sTCP:LISTEN
```

用自有应用 PID 代替示例数字。检查串口文件被哪个进程占用时，核对输出中的访问模式和权限。显示进程号与文件名可能受权限、命名空间和 mount namespace 影响。[lsof 手册](https://github.com/lsof-org/lsof/blob/master/Lsof.8)

## 排查卸载与启动失败

对于当前目录下“device busy”问题，先识别打开该挂载的进程和工作目录；对于轮转中仍占用的日志文件，检查进程是否持续持有旧 inode。全目录递归枚举可能消耗较多时间，先按 PID、文件或端口缩小范围。

## 这个设备节点还被谁打开着

先拿进程号，再只查这个 PID：

```sh
lsof -p "$(pidof my-service)"
lsof /dev/i2c-1
```

演示现场看到同一个设备节点同时被两个守护进程持有。先看两边的 FD 类型、打开模式、服务重启时间，再判断资源有没有独占约束。若是删除后还占空间的日志，检查输出中的 `(deleted)`。`lsof` 输出含完整路径和用户名，对外分享前脱敏。

[返回测试工具选型总览](../test-tools-overview/)
