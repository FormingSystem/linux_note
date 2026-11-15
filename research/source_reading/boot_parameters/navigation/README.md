---
id: research.boot_parameters.navigation.index
title: "Linux启动参数源码阅读索引"
kind: source
status: evolving
domains:
  - boot
  - linux
  - source_reading
---

# 第1章\_Linux启动参数源码阅读索引

U-Boot 已把最终设备树放进 RAM，并按启动协议交出它的地址。接下来要查清的不是“Linux 能否找到这个地址”，而是地址指向的哪些字节会成为内核命令行，谁会消费其中的参数，以及哪些信息继续交给第一个用户进程。本目录负责这个 **Linux 接收侧** 的版本化阅读任务。

概念与操作先读 [U-Boot 环境变量怎样成为 Linux 启动参数](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md)。发送侧的环境查询、设备树修改和入口寄存器设置属于 [U-Boot 源码导航](../../uboot/navigation/README.md#1.1_从读者问题选择模块)，不在本目录重复展开。

## 1.1\_从交接地址追到参数消费者

| 阅读任务 | 模块概念导读 | 唯一实现讲解 |
| --- | --- | --- |
| 区分 DTB、内核命令行副本与 init 参数，完成一次接收过程 | [Linux 启动参数接收与分派导读](P01_Linux启动参数接收与分派导读.md#1.1_先把传输对象和消费者分开) | [状态载体与端到端时序](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.1_状态载体与端到端时序) |
| 解释 AArch64 x0 与 ARM32 r2 的不同，核对配置对输入的改写 | [接收阶段与配置分支](P01_Linux启动参数接收与分派导读.md#1.2_沿六个阶段追踪字节和所有权) | [ARM64 入口](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.2_ARM64怎样保留并验证DTB地址)、[OF 命令行](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.3_OF怎样复制bootargs并应用配置)、[ARM32 分支](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.4_ARM32怎样选择DT或ATAGS) |
| 区分 early 参数、普通参数、模块参数与 init 的 argv/envp | [消费者与观察点](P01_Linux启动参数接收与分派导读.md#1.3_按消费者读参数而不是按外形猜用途) | [副本生命周期](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.5_setup_command_line为什么保留两个副本)、[解析顺序](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.6_early参数与参数表怎样分时消费)、[未知项与分隔符](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.7_未知参数和双横线怎样改变init输入) |
| 判断 /proc/cmdline 究竟证明了什么 | [逐段观察](P01_Linux启动参数接收与分派导读.md#1.4_用观察点定位变化发生在哪一段) | [/proc/cmdline 与运行边界](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.8_proc_cmdline展示保存文本而非消费结果) |

## 1.2\_版本身份与证据边界

本目录固定 NXP 官方 `linux-imx` 的 Linux 6.12.20 发布提交 `dfaf2136deb2af2e60b994421281ba42f1c087e0`、标签 `lf-6.12.20-2.0.0`；完整身份见 [Linux 源码基线](../../linux/SOURCE_BASELINE.md#1.1_当前来源)。这是同时含 ARM32 与 ARM64 实现的源码树，不是把两种启动协议混合成一个运行现场。

2026-11-14 重新核对时，开发工作树 HEAD 为 `7b60e547d2783f8fee61ff7d7be3e066825b9c3a`，因此本次使用固定发布提交的 Git 对象读取实现。当前工作树 `.config` 为 ARM32、`CONFIG_OF=y`、`CONFIG_PROC_FS=y`，`CONFIG_CMDLINE="noinitrd console=ttymxc0,115200"`，未启用 `CMDLINE_EXTEND`、`CMDLINE_FORCE`。这一观察不证明 ARM64 配置，也不证明目标机器正在运行这份配置。

已保存的 [init/main.c](../../linux/init/main.c)、[kernel/params.c](../../linux/kernel/params.c)、[ARM 启动协议](../../linux/Documentation/arch/arm/booting.rst) 与 [ARM64 启动协议](../../linux/Documentation/arch/arm64/booting.rst) 本次均与固定提交逐文件核对 Git blob 一致。其余源码在实现页链接官方仓库的固定提交，不伪装成已保存的本地原件。本轮完成源码与链接核对，未执行目标编译、内核启动或实板传参实验。
