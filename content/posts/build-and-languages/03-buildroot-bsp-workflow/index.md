---
title: "Buildroot：从配置到镜像，再导出工具链"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "buildroot-bsp-workflow"
weight: 72
description: "用 QEMU 跑通上游 Buildroot，再回到板卡 SDK 定制 rootfs 和导出工具链。"
summary: "用 QEMU 跑通上游 Buildroot，再回到板卡 SDK 定制 rootfs 和导出工具链。"
categories: ["Linux","嵌入式系统"]
tags: ["Buildroot","rootfs","SDK"]
toc: true
---

## Buildroot 负责做整套系统

网关或控制器的应用清单固定时，Buildroot 用来生成 Linux rootfs，也可以编 bootloader、内核和交叉工具链。它是构建系统。最后跑的是构建出的 Linux 镜像，系统里有哪些包取决于配置。举个实际决策：要加 `ethtool` 到所有设备，改 defconfig 里的包配置，重建镜像，再验证升级和回滚。

## 没板子也能先走一遍构建目录

在解压的上游 Buildroot 源码中执行。先按版本手册安装主机依赖，并确认对应版本有这个 QEMU defconfig。这里选通用 AArch64 虚拟硬件，生成物只给 QEMU 练手。

```sh
make list-defconfigs | grep qemu_aarch64_virt
make O="$PWD/out-qemu" qemu_aarch64_virt_defconfig
make O="$PWD/out-qemu"
ls -lh out-qemu/images
```

预期在 `out-qemu/images/` 看见内核和根文件系统镜像。用对应版本的 QEMU 启动脚本（如存在）或按 `board/qemu/aarch64-virt/readme.txt` 运行。将手册的输出路径换成本例的 `out-qemu/`，命令类似：

```sh
qemu-system-aarch64 -M virt -cpu cortex-a53 -nographic \
    -kernel out-qemu/images/Image -append 'rootwait root=/dev/vda console=ttyAMA0' \
    -drive file=out-qemu/images/rootfs.ext4,if=none,format=raw,id=rootdisk \
    -device virtio-blk-device,drive=rootdisk
```

启动到串口登录提示后，在系统里跑 `uname -m`，预期是 `aarch64`。换开发板用该板 SDK 的 defconfig、内核和打包步骤。比如 [Luckfox Lyra 的 RK3506 构建流程](../rk3506-linux-buildroot-notes/) 有自己的板型和介质菜单。[Buildroot 手册](https://buildroot.org/downloads/manual/manual.html)

## 想把包和配置一起留存

```sh
make O="$PWD/out-qemu" menuconfig
make O="$PWD/out-qemu" savedefconfig BR2_DEFCONFIG="$PWD/qemu-lab_defconfig"
make O="$PWD/out-qemu" sdk
```

平时用 `menuconfig` 选软件包，用 `savedefconfig` 保存精简配置。系统文件可以放 rootfs overlay，自有服务经常要重建时宜用独立包规则或 `BR2_EXTERNAL`，便于固定版本。`images/` 里面是给设备或 QEMU 的镜像。`target/` 是构建中的文件树，最终属主、权限和设备节点应以生成镜像为准。`host/` 里有开发机工具与目标 sysroot。`make sdk` 生成 SDK 压缩包，解包后按该版本说明执行 `relocate-sdk.sh`，再从 `bin/` 认具体工具链前缀。[Buildroot SDK 说明](https://buildroot.org/downloads/manual/manual.html#_using_the_generated_toolchain_outside_buildroot)

## 去掉包时，重建干净输出再判断

Buildroot 的增量构建不负责彻底卸掉旧依赖。切换工具链或 libc、改目标架构、移除包以后，开一个新的 `O=` 目录，载入已保存的 defconfig 重建。第一次上板保留镜像和 config，开机用 `cat /etc/os-release`、`uname -r` 和工具版本核对。应用要匹配本镜像导出的 SDK，详细检查见 [交叉工具链笔记](../embedded-cross-toolchain-abi/)。

[回到系统方案选型总览](../embedded-linux-build-overview/)
