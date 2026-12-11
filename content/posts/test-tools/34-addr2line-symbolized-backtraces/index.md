---
title: "addr2line：把地址解析为源代码位置"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "addr2line-symbolized-backtraces"
weight: 63
description: "结合匹配符号文件将程序地址还原到源码行。"
summary: "结合匹配符号文件将程序地址还原到源码行。"
tags: ["符号化","崩溃分析"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 从原始地址查行号

使用目标文件的符号表和程序收到的 PC 或回溯地址。

```sh
addr2line -e ./demo -f -C -i 0x1234
```

`-f` 显示函数名，`-C` 还原 C++ 名称，`-i` 展开内联帧。示例地址仅用于说明，必须替换成匹配二进制中的地址。

## 处理 PIE 和共享库地址

对位置无关可执行文件，运行时地址通常包含装载基址。将绝对 PC 减去该 ELF 的装载偏移量（load bias），再用对应 ELF 查询。用 `/proc/<pid>/maps` 和 `readelf -lW` 配对文件偏移与 PT_LOAD 虚拟地址，避免从代码段起点误算。共享库单独查该库的映射和符号。[GNU binutils addr2line 手册](https://sourceware.org/binutils/docs/binutils/addr2line.html)

## 保留构建标识

归档精确 ELF、core、加载地址、build ID 和构建选项。最终符号化结果标明原始 PC、模块偏移与源码版本。

## 先减装载偏移，再查代码

演示记录里，没有带源码行的现场回溯给出 PC `0x555555555234`。核对匹配映射和 LOAD 段后得到 load bias `0x555555554000`。相减得到 ELF 地址 `0x1234`，此时再跑 `addr2line -e ./demo -f -C -i 0x1234`，样例可能定位到 `parse_frame` 的 `decoder.c:57`。

若输出还是 `??:0`，先查 build ID 和文件里是否有 DWARF，再查是否减错映射。MCU 裸机 ELF 若在链接地址直接执行，优先把固件回溯的 PC 按该架构规则整理后直接查对应 ELF。

[返回测试工具选型总览](../test-tools-overview/)
