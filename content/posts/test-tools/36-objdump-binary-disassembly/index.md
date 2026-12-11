---
title: "objdump：汇编、重定位和指令分析"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "objdump-binary-disassembly"
weight: 65
description: "反汇编目标 ELF 并检查函数、重定位和目标指令。"
summary: "反汇编目标 ELF 并检查函数、重定位和目标指令。"
tags: ["反汇编","工具链"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 明确目标架构后反汇编

```sh
objdump -d -C ./demo
objdump -S -l -C ./demo
objdump -t ./demo
objdump -r ./demo.o
```

工具链需支持该目标架构。`-S -l` 合并可用的源码行信息，`-t` 查看符号表，`-r` 查看重定位。剥离过调试信息的发布文件不一定带有源代码映射。[GNU binutils objdump 手册](https://sourceware.org/binutils/docs/binutils/objdump.html)

## 追踪调用路径

在异常地址附近查看实际指令、分支和调用顺序，并与 GDB 的寄存器和栈回溯对照。反汇编行号依赖匹配编译版本，不能仅靠相近源码推断正在运行的机器码。

## 现场用的 ELF 别拿错

只在已授权的目标程序上分析，归档 ELF、编译器版本和构建选项。

## 崩溃地址旁边反汇编几条指令

先用与 core 对应的 ELF，确认反汇编格式与目标架构匹配：

```sh
objdump -dS --line-numbers --start-address=0x1200 --stop-address=0x1240 ./demo
```

演示检查到地址 `0x1234` 是一次通过空指针取成员的 load。实际排查把崩溃 PC、附近寄存器和 core 的内存映射一起看，单条 load 不够证明上层为什么给了空指针。若是 stripped 文件，换带 build ID 匹配的未剥离 ELF。

[返回测试工具选型总览](../test-tools-overview/)
