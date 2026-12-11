---
title: "ss：套接字、队列与 TCP 状态"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ss-socket-diagnostics"
weight: 33
description: "从监听地址、连接状态、收发队列及 TCP 内部信息定位网络程序问题。"
summary: "从监听地址、连接状态、收发队列及 TCP 内部信息定位网络程序问题。"
tags: ["TCP","套接字"]
categories: ["Linux","通信"]
toc: true
---

## 检查监听与活动连接

```sh
ss -ltnp
ss -lunp
ss -tan state established
ss -tin state established '( sport = :8080 or dport = :8080 )'
```

`-l` 查看监听套接字，`-n` 保留数字地址和端口，`-p` 尝试显示进程信息。读取其他用户的进程信息可能需要额外权限。同机访问正常而其他测试设备连接失败时，先检查服务是否仅绑定回环地址。

## 区分连接队列与传输队列

已连接套接字的 `Recv-Q` 和 `Send-Q` 用于观察数据在接收侧和发送侧的积压。监听套接字上的队列含义随状态而变，TCP 监听行反映等待 accept 的队列占用和上限。`-i` 提供 RTT、重传、拥塞窗口等 TCP 内部信息，字段取决于内核和连接状态。[iproute2 的 ss 手册](https://git.kernel.org/pub/scm/network/iproute2/iproute2.git/tree/man/man8/ss.8)

## 把快照关联到故障窗口

在超时前后对同一四元组各保存一次输出。接收队列持续增长时，核对应用读取速度和线程状态。发送积压且伴随重传增长时，再用受控抓包区分丢包、对端零窗口与确认延迟。

## 服务端口在听，队列有没有动

复现客户端连上但无响应时，隔一秒采三次：

```sh
ss -ltnp 'sport = :8080'
ss -tinmp state established '( sport = :8080 )'
```

看同一连接的 `Recv-Q` 和 `Send-Q`。演示记录里连接队列的 `Recv-Q` 连续是 0、4096、8192，说明用户态读取落后于收包。单次队列非零很正常，重复增长才值得追应用的阻塞点。

[返回测试工具选型总览](../test-tools-overview/)
