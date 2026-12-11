---
title: "BSP 到底包含什么：从 Bootloader、DTB 到 rootfs"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "embedded-linux-bsp-boot-dtb"
weight: 76
description: "用串口启动日志判断是 bootloader、内核与设备树，还是 rootfs 配置的问题。"
summary: "用串口启动日志判断是 bootloader、内核与设备树，还是 rootfs 配置的问题。"
categories: ["Linux","嵌入式系统"]
tags: ["BSP","U-Boot","设备树","内核模块"]
toc: true
---

## 开机没有画面，先听串口

BSP 是一块板能启动、能操作外设所需的软件支持。典型启动路径是 Boot ROM → 启动加载组件（含 DDR 初始化，视平台而定）→ bootloader → 内核和 DTB → rootfs → init。不同板会加不同固件、镜像格式、分区或验证环节。U-Boot 的 FIT 可以把内核、DTB 等打成一组配置，是否使用 FIT 以板商为准。[U-Boot FIT 文档](https://docs.u-boot.org/en/latest/usage/fit/index.html)

| 串口现象 | 我会先查 |
| --- | --- |
| 完全没日志 | 接线电平、波特率、供电、启动介质和启动模式；有些早期阶段本来不发串口 |
| U-Boot 有输出但进不了内核 | 启动分区、镜像格式、加载地址、内核与 DTB 的选取 |
| `VFS: Unable to mount root fs` | `root=` 参数、存储控制器、文件系统是否内建或有 initramfs 支持 |
| 有 shell，但外设没出现 | DTB、pinmux、电源/时钟、驱动配置以及实际载板走线 |

## 改了设备树，先确认启动用的真是这一份

```sh
uname -r
cat /proc/cmdline
tr '\0' '\n' < /proc/device-tree/model
tr '\0' '\n' < /proc/device-tree/compatible
mount | head
```

板上通常可以在 `/proc/device-tree` 或 `/sys/firmware/devicetree/base` 查看活动设备树。看到型号、`compatible` 不属于手上的板，先回头看启动配置和 DTB。设备树描述硬件拓扑和资源，驱动还要编进内核或模块。改了驱动源码可换模块，但切换系统之前先保留整套可回退的启动镜像和配置。[内核设备树使用模型](https://docs.kernel.org/devicetree/usage-model.html)

## 模块要对着运行内核构建

下面的 `KDIR` 用匹配板卡的**内核构建输出**，外部模块 Makefile 包含自己的 `obj-m`。ARM32 将 `ARCH` 改为 `arm` 并使用对应前缀：

```sh
KDIR=/path/to/sdk/kernel-out
make -C "$KDIR" M="$PWD" ARCH=arm64 CROSS_COMPILE=/opt/sdk/bin/aarch64-linux-gnu- modules
modinfo -F vermagic ./my_driver.ko
```

匹配 `uname -r`、内核配置、符号版本和模块签名要求。内核启用 `CONFIG_MODVERSIONS` 时，需要匹配构建生成的 `Module.symvers`，仅运行 `modules_prepare` 不会生成它。遇到 `invalid module format`，查板上 `dmesg` 给出的具体原因，先恢复匹配工件，不绕过校验。[Linux 外部模块文档](https://docs.kernel.org/kbuild/modules.html)

量产前我会归档板卡版本、BSP 源码版本、内核配置、DTB 名、rootfs、烧录介质、分区布局和恢复步骤。后面做 [异构核联调](../linux-mcu-amp-toolchains/) 时，还要把实时核固件和 Linux 镜像当一组版本。

[回到系统方案选型总览](../embedded-linux-build-overview/)
