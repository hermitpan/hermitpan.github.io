---
title: "tcpdump：板卡抓包与时间线"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "tcpdump-packet-capture"
weight: 35
description: "用捕获过滤器限定自有测试流量，保存报文并检查抓包丢弃。"
summary: "用捕获过滤器限定自有测试流量，保存报文并检查抓包丢弃。"
tags: ["抓包","libpcap"]
categories: ["Linux","通信"]
toc: true
---

## 从本机回环捕获开始

在一个终端开始抓包，另一个终端运行 `ping -c 4 127.0.0.1`。回环练习应看到四组 ICMP 请求与应答。`-c 8` 限定捕获数量，`-w` 写入文件，`-nn` 保留数字地址与端口。

```sh
sudo tcpdump -i lo -nn -c 8 -w loopback-test.pcap 'icmp and host 127.0.0.1'
tcpdump -nn -tttt -r loopback-test.pcap
```

## 限定接口和过滤范围

在板卡上替换成实际网口与自有测试服务的端口，例如抓 `tcp port 8080`。先短时采样并按需要指定 `-s` 的截取字节数。把文件保存在测试环境，分享时先处理报文中的业务字段。捕获终端退出统计中的 `dropped by kernel` 表示捕获链路的丢弃，需要纳入分析。[tcpdump 官方手册](https://www.tcpdump.org/manpages/tcpdump.1.html)

## 用两端记录定位

按 TCP 四元组、序号和 ACK 对齐两端的报文。比较两端时间戳前先说明时钟是否同步。选择从发送端或接收端观察发包间隔时，记下接口与卸载配置。需要逐流检查时，在本地分析同一份 pcap。

## 只抓可回答问题的那几包

用已知的测试主机和端口缩窄范围，先确认磁盘空间。目标板上运行一轮受控请求，数到 50 包即停止：

```sh
sudo tcpdump -i eth0 -nn -s 0 -c 50 -w /tmp/request.pcap 'host 192.0.2.10 and tcp port 8080'
tcpdump -nn -tttt -r /tmp/request.pcap
```

演示时间线里请求发出后 0.200 s 收到首个 ACK，0.800 s 后才看到应用响应数据。先对照客户端日志，再查延迟究竟在重传、服务处理还是响应发送。保存 pcap 时顺便记录实际写盘接口和 tcpdump 结束时的 dropped by kernel 数量。

[返回测试工具选型总览](../test-tools-overview/)
