---
title: "ip：接口、地址、路由与邻居"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ip-network-diagnostics"
weight: 32
description: "用 iproute2 核对网络接口、源地址、下一跳和邻居解析。"
summary: "用 iproute2 核对网络接口、源地址、下一跳和邻居解析。"
tags: ["iproute2","路由"]
categories: ["Linux","通信"]
toc: true
---

## 先判断问题停在哪一层

从链路、地址、路由、邻居按顺序检查。`192.0.2.10` 是说明用地址，执行时替换为受控测试网段的对端。

```sh
ip -br link
ip -br address
ip -s link show dev eth0
ip route get 192.0.2.10
ip neigh show dev eth0
ip rule show
```

## 解读选路与邻居状态

`ip route get` 显示内核对该目的地址的选路结果，重点核对 `dev`、`via` 和 `src`。结合 `ip rule` 检查策略路由。如果地址属于本地直连网段，检查解析的是对端地址。经网关时从下一跳地址入手。

邻居状态 `STALE` 表示缓存项暂未重新确认，后续使用时仍可能有效。`INCOMPLETE` 或 `FAILED` 持续出现时，核对 VLAN、地址掩码和下一跳响应。[iproute2 的 ip 手册](https://git.kernel.org/pub/scm/network/iproute2/iproute2.git/tree/man/man8/ip.8)

## 现场采样

在同一个网络命名空间保存正常和故障时的输出。接口在容器内时，宿主机的接口、路由与邻居表属于另一个视角。对随时间变化的地址或载波状态，可短时运行 `ip monitor link address route`。

## 链路通了，报文走哪张网卡

先跑 `ip -br link`、`ip -br addr`，再对目标地址查路由：

```sh
ip route get 198.51.100.10
```

演示输出是 `198.51.100.10 via 192.0.2.1 dev eth1 src 192.0.2.50`。我就沿着 `eth1` 去看 VLAN、邻居项、交换机端口和抓包。板子明明配了业务 IP 却选了 `wlan0`，常见原因是路由 metric 或策略路由。先保存完整的 `ip rule` 和 `ip route show table all`，不要先删默认路由试运气。

[返回测试工具选型总览](../test-tools-overview/)
