---
title: "can-utils：SocketCAN 报文与虚拟总线"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "can-utils-socketcan"
weight: 38
description: "用 candump 检查 CAN 报文，在 vcan 上复现 SocketCAN 收发。"
summary: "用 candump 检查 CAN 报文，在 vcan 上复现 SocketCAN 收发。"
tags: ["SocketCAN","CAN FD"]
categories: ["Linux","通信"]
toc: true
---

## 用虚拟接口做收发验证

目标内核需包含 `vcan`，模块化构建时先加载该模块。以下命令只对虚拟网络接口执行。

```sh
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set vcan0 up
candump -L vcan0
```

在另一终端运行 `cansend vcan0 123#11223344`，检查捕获结果中的 ID 和载荷。结束后停止 `candump`，再运行 `sudo ip link del dev vcan0` 清理。虚拟总线验证应用报文和 SocketCAN 接口，硬件位时序需要实物总线。

## 在实际设备读取状态

对已按台架配置启用的 CAN 口，先读接口状态与计数，再窄范围记录。`123:7FF` 是以常见的 11 位 ID 掩码匹配低 11 位等于 `0x123` 的过滤条件，若需限定标准数据帧还应在掩码中考虑扩展与远程帧标志。

```sh
ip -details -statistics link show dev can0
candump -L 'can0,123:7FF'
```

## 联调记录

保存接口状态、仲裁与数据段速率、错误计数、报文 ID、帧格式和时间戳。定时抖动需说明是 SocketCAN 时间戳、硬件时间戳还是总线波形测量。[can-utils 上游仓库](https://github.com/linux-can/can-utils) · [SocketCAN 内核文档](https://docs.kernel.org/networking/can.html)

## 先用 vcan 练报文格式

实验机配置 `vcan0` 后，另开终端运行 `candump -L vcan0`，再从本地发送一帧标准 CAN 数据帧：

```sh
cansend vcan0 123#11223344
```

演示记录为 `(时间戳) vcan0 123#11223344`，仲裁 ID 为 `0x123`，数据长度为 4。vcan 只能验证软件报文格式和应用流程；排查终端电阻、ACK、总线错误计数或实际仲裁必须接 CAN 控制器和收发器，查看 `ip -details -statistics link show can0`。

[返回测试工具选型总览](../test-tools-overview/)
