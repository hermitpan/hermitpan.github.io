---
title: "RK3588 上板笔记：64 位 Linux 与多媒体 BSP"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "rk3588-linux-bsp-notes"
weight: 77
description: "以 RK3588 板卡为例，从现成镜像跑到应用交叉编译，并单独验证硬件加速。"
summary: "以 RK3588 板卡为例，从现成镜像跑到应用交叉编译，并单独验证硬件加速。"
categories: ["Linux","嵌入式系统"]
tags: ["RK3588","AArch64","BSP"]
toc: true
---

## 先从一份能跑外设的镜像开始

RK3588 的 Linux 主核是 AArch64，组合为四个 Cortex-A76 和四个 Cortex-A55。它适合多媒体和边缘计算，但项目真正用到的功能得在自己的板上验。比如 Radxa ROCK 5B 下载页提供板型对应的 Debian 镜像，也把 5B 和 5B+ 镜像分开列。没有明确写支持自家板的 Ubuntu 镜像时，先用已知可用的厂商 Linux。米尔 MYC-JR3588 则有自己的 Yocto 镜像和发布流程。[Radxa 镜像页](https://docs.radxa.com/en/rock5/rock5b/download) · [米尔 MYC-JR3588 资料](https://www.myir.cn/product/som/rk3588/myc-jr3588.html)

拿到板卡先看准确子型号、存储/启动方式和厂商固件。开发内核或设备树以前先留住原始镜像和串口日志。修改阶段优先从可移除介质验证，具体从 SD、eMMC 或 NVMe 启动的前置条件看本板说明。

## 先跑 AArch64 小程序，再上媒体应用

```sh
uname -m
uname -r
tr '\0' '\n' < /proc/device-tree/model
cat /etc/os-release
ip -br link
ls /dev/dri /dev/video* /dev/media* 2>/dev/null
```

AArch64 板卡先按 [交叉工具链笔记](../embedded-cross-toolchain-abi/) 用同一套 SDK 编 `hello`，传板运行。硬件路径另测：用板商支持的最小解码/摄像头示例，喂一个固定分辨率、编码格式与帧率的本地片段。留输入格式、驱动版本、实际解码后端、输出帧数、掉帧和 CPU 占用。仅看到 `/dev/video0` 或能播放视频，还不能确定用上了硬件解码；比较软件路径和厂商支持的硬件路径再下结论。

## NPU 和内核应用也分两条构建线

瑞芯微 RKNN Toolkit2 支持 RK3588 系列。模型转换发生在开发机，目标板跑配套 runtime，内核侧还要有对应驱动。先归档模型、转换工具版本、模型输入布局和量化方式。板端先跑官方小模型，观察能否初始化以及相同输入的输出是否符合预期，再换项目模型。把 CPU / NPU 性能对比限定为同批输入，不把模型转换耗时混到板端推理耗时里。[瑞芯微 RKNN Toolkit2](https://github.com/airockchip/rknn-toolkit2)

要从现成发行版换成 Buildroot 或 Yocto 时，先复制已有可用功能清单。内核、驱动、用户态运行库和 firmware 一起收口。媒体栈最小验证没通过前，先别叠加换内核、换 rootfs、换应用框架三项变动。

[回到系统方案选型总览](../embedded-linux-build-overview/)
