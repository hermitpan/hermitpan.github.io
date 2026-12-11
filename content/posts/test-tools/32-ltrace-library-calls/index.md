---
title: "ltrace：用户态库调用跟踪"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ltrace-library-calls"
weight: 61
description: "观察程序与动态库接口交互，补充系统调用轨迹。"
summary: "观察程序与动态库接口交互，补充系统调用轨迹。"
tags: ["用户态调试","动态库"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 从短时、单进程采样开始

ltrace 跟踪用户态动态库函数，不能代替 strace 观察内核系统调用。先在测试设备上限定进程和调用集。

```sh
ltrace -f -c -e malloc+free -- ./demo --test
ltrace -f -T -o demo-ltrace.txt -- ./demo --test
```

## 解释跟踪边界

调用序列会受到符号可见性、内联、静态链接和目标架构影响。汇总是所选调用的累计统计，不是每次函数的实时延迟。考虑用对应版本的调试符号以及项目约定的 ABI 进行解释。[ltrace 项目文档](https://ltrace.org/)

## 与 strace 区分

库调用显示在用户态 ABI 周围的函数交互；strace 显示系统调用和内核返回的错误码。先用低开销基线重现问题，再用窄过滤观察一轮。

## 用户态库函数有没有走到预期分支

只对自己能重现的程序跟踪，按需缩小符号范围：

```sh
ltrace -f -e 'open*+read+write+malloc+free' ./demo --self-test
```

演示日志里申请 64 字节后没有看到相应 free 调用。先沿着返回路径检查目标生命周期，再回到 Valgrind 确认退出时是否真正泄漏。静态链接函数、内联代码和自定义系统调用包装可能不会出现在 ltrace 结果中；运行时间也会增加，需标明跟踪条件。

[返回测试工具选型总览](../test-tools-overview/)
