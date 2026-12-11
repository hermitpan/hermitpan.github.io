---
title: "Yocto：有多块板或多个产品时，怎么用 layer 管"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "yocto-bsp-workflow"
weight: 73
description: "理解 Poky、BitBake、BSP layer、镜像 recipe 和与镜像匹配的应用 SDK。"
summary: "理解 Poky、BitBake、BSP layer、镜像 recipe 和与镜像匹配的应用 SDK。"
categories: ["Linux","嵌入式系统"]
tags: ["Yocto","BitBake","SDK"]
toc: true
---

## 多个产品共用一份系统时

有一块板、两三个私有包，可以先用 Buildroot。要维护多块板的同一套应用，或者要复用产品层、生成多个镜像和与之配对的 SDK，可考虑 Yocto Project / OpenEmbedded。理解文件放哪儿更重要：BSP layer 管机器和板级支持，应用 layer 放自己的 recipe，产品镜像 recipe 装入要发布的软件。

`MACHINE` 选硬件，`DISTRO` 选策略，镜像 recipe 决定文件系统内容。Poky 是一套参考发行版和构建环境，BitBake 按 recipe 执行任务。换板时去板商的发布清单查 BSP layer 分支和 `MACHINE`，各 layer 用同一个兼容版本系。[Yocto 快速构建手册](https://docs.yoctoproject.org/brief-yoctoprojectqs/index.html)

## 先用 QEMU 验证一次，再换到厂商 MACHINE

在已经按所选版本手册准备好的 Poky 源码根目录执行。下面先初始化构建环境：

```sh
source oe-init-build-env build-lab
```

这条命令会切换到 `build-lab/`。在当前目录的 `conf/local.conf` 中把 `MACHINE` 设为 `qemuarm64`，再构建并运行：

```sh
bitbake core-image-minimal
runqemu qemuarm64 nographic
```

预期看到 QEMU 串口登录提示。镜像产物通常在 `tmp/deploy/images/qemuarm64/`。改到厂商板型时，先换到板商支持的发行分支，添加所需 layer，再使用相应 `MACHINE` 和产品镜像名。日常项目把镜像和自定义包保存在自己的 layer，`local.conf` 适合短期验证。

## 应用同事需要的是镜像配套的 SDK

```sh
bitbake core-image-minimal -c populate_sdk
ls tmp/deploy/sdk
```

继续在已加载构建环境的 shell 操作。把生成的 SDK 安装脚本交给应用侧。安装后在新的 shell 里 `source` 安装目录中实际的 `environment-setup-*` 文件，检查 `$CC` 和 `$SDKTARGETSYSROOT`，保留其中的架构和 sysroot 选项。这个任务不需要应用侧重跑整个镜像构建。换了 MACHINE、镜像依赖或 SDK，旧的 CMake 构建目录不要混用。[Yocto 标准 SDK 手册](https://docs.yoctoproject.org/sdk-manual/using.html)

CI 里记录各 layer 的 commit、MACHINE、DISTRO、镜像名和 SDK 文件名。共享下载和 sstate 缓存能缩短构建；每次改动镜像内容仍然要重新验证启动和关键外设。

[回到系统方案选型总览](../embedded-linux-build-overview/)
