---
id: markbook.topic.rcu
title: "RCU MarkBook"
kind: publication
status: evolving
domains:
  - linux
  - synchronization
  - rcu
---

# 第1章\_RCU\_MarkBook

## 1.1\_阅读定位

《深入理解 Linux RCU》把仓库中按职责分层保存的 RCU 权威材料重新编排为一条连续问题链：先从并发读写与对象回收问题推演抽象机制，建立通用 API；再提炼保护域、reader 状态、GP 请求、局部证据、汇聚、结果交付和初始化七项共同实现职责，并据此解释分类；随后分别闭合普通 Tree RCU、SRCU、Tasks 与 Tiny 的背景、原理和当前已有源码证据，最后用对象生命周期、工程应用、检查与选择收束。

知识正文、源码导航、逐函数实现和实验仍保存在各自权威目录，书内则按阅读问题交错出现。读者读完一个模块的原理后即可核对对应状态地址、调用路径或实验，不再先读完全部机制、隔两卷再寻找源码。

本目录只保存发行入口和按月冻结的派生产物。技术事实仍在原始专题、源码研究和实验目录维护，不能直接修改发行版 HTML 来代替正文修订。

## 1.2\_发行入口

- [打开当前版本](latest.html)
- [2026.09 月刊](releases/2026.09/index.html)
- [2026.09 来源与产物台账](releases/2026.09/publication.json)
- [2026.08 月刊（已显式刷新）](releases/2026.08/index.html)
- [2026.08 来源与产物台账](releases/2026.08/publication.json)

后续每月版本由 `catalog.json` 记录。生成成功不代表内容已经完成人工评审；人工确认程度以[知识库专题阅读与评审地图](../../../atlas/maps/knowledge_review_map.md#1.5_知识正文)为准。

2026.09 是当前版本，也是首次按常规月度窗口生成的版本；其来源仓库当时处于 clean 状态，具体提交、逐文件哈希和产物哈希以 [2026.09 来源与产物台账](releases/2026.09/publication.json)为准。2026.08 是首次建刊月份，维护者曾于 2026-08-30 明确授权覆盖刷新；该历史版本的证据单独保存在 [2026.08 来源与产物台账](releases/2026.08/publication.json)中。已经发布的两个月份都保持不可变，普通内容修订进入下一期。

当前 [编排清单](../../manifests/rcu.json) 已采用下一期的七卷交错编排，收录 59 篇来源文档和 2 个实验附件；`latest.html` 仍指向已经冻结的 2026.09 产物，其台账记录 51 篇来源文档和 2 个附件。两者是不同时间点的内容，不能从清单新增了章节就推断当前月刊也有这些章节。在到达下一月发布窗口或再次获得明确覆盖授权前，不用新清单重写 2026.08 或 2026.09。

要阅读正在维护的最新版，请进入 [RCU 专题大纲](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/rcu/大纲.md) 与 [Linux 6.12 RCU 源码阅读索引](../../../research/source_reading/rcu/navigation/P01_Linux_6.12_RCU源码总阅读索引.md)。要复现某一期的内容，则使用上面的月份入口并保留对应台账。历史台账中有未提交来源时，单凭其中的 Git `HEAD` 不能重建这些未提交字节；详细验证边界见 [MarkBook 维护说明](../../README.md#1.4_维护命令)。

冻结产物按发行时的字节摘要验证。Windows 检出若改变换行，即使文字看起来相同，也会导致摘要不同；应先与原 Git blob 核对，再恢复正确字节，不能修改台账接受差异。书外引用是否仍可跳转则是另一项检查：它受当前知识目录变化影响，不能用产物哈希相符代替链接检查。

### 1.2.1\_旧月刊书外引用的当前入口

两期月刊保留发行时的正文与相对路径。它们引用的部分仓库材料已经迁移；继续阅读现行知识时，请从下表进入。表中只维护跳转，不复制历史或当前正文；原月刊 HTML、来源记录与产物哈希保持不变。

| 旧月刊中的引用 | 当前阅读位置 |
| --- | --- |
| Linux 内存顺序专题 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/大纲.md) |
| IPI（Inter-Processor Interrupt，处理器间中断） | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/asynchrony/interrupts/P10_SMP_与中断亲和性_IPI_机制.md#10.5_CPU主动通知另一核时工作内容放在哪里) |
| 中断下半部机制 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/asynchrony/interrupts/P07_中断下半部机制与驱动中的选择.md#7.4_其他下半部也有自己的状态_不能按新旧或名字选型) |
| release/acquire 发布协议 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P04_release_acquire_发布协议.md) |
| 数据依赖、控制依赖与 RCU 取得 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P05_数据依赖_控制依赖与RCU取得.md) |
| kref 与 RCU | [现行正文与讲解](../../../knowledge/kernel/object_lifetime/kref/P10_kref_与_RCU.md) |
| Linux Lockdep 专题 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/大纲.md#1.1_专题定位) |
| Lockdep 配置、亲手实验与报告解读 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P08_配置_亲手实验与报告解读.md#8.1_先把使用资格变成环境检查) |
| lock_class_key 与 lockdep_map 身份结构 | [现行正文与讲解](../../../research/source_reading/lockdep/source_explanations/include/linux/lockdep_types.h.md#1.2_lock_class_key与lockdep_map身份结构) |
| RCU 与子系统检查适配 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P07_RCU与子系统检查适配.md#7.5_从通用Lockdep到RCU实现的证据边界) |
| Linux kernel 目录结构说明 | [现行正文与讲解](../../../knowledge/kernel/architecture/source_tree/Linux_kernel_目录结构说明.md) |
| 哈希表并发保护与 RCU | [现行正文与讲解](../../../knowledge/kernel/data_structures/哈希表_Hash_Table/P03_高级进阶与性能调优/P04_并发保护与RCU机制_多核下的读写博弈.md) |
| Linux 时间基础与 timekeeping 框架速览 | [现行正文与讲解](../../../knowledge/kernel/synchronization_and_asynchrony/asynchrony/timers/P02_Linux_时间基础与_timekeeping_框架速览.md#2.5_NO_HZ_/_高精度定时器配置对驱动的影响) |

从正文回看历史版本时，应同时保留该期台账的版本与验证边界；当前入口中的新结论不自动成为旧期刊已经验证的内容。

## 1.3\_内容分卷

下面描述 **当前清单为下一期准备的阅读顺序**。各月已经发行的章节以该月成书目录为准。

1. **问题背景、抽象契约与应用接口**：从读写锁和对象回收缺口走到同步 / 异步回收、失败清理与模块退出。
2. **实现抽象、分类依据与源码坐标**：先建立七项共同实现职责，再区分保护域、底层实现、执行模型、GP 策略、callback 策略和检查设施。
3. **普通 Tree RCU 原理、初始化与源码闭环**：以 S0～S9 为主线，把读侧证明、配置与树形容量、`rcu_init()`、早期请求交接、GP、QS、节点汇聚、callback、同步等待与批处理、慢路径、源码和现有实验交错编排；回调分段与 NOCB 执行交接分别解释。
4. **SRCU 背景、原理与实现**：连续阅读可睡眠 reader 的需求、双 index 状态机、模块导读和逐函数实现，再追踪实例建立、扩展和销毁。
5. **Tasks RCU 家族背景、原理与源码导读**：区分 Tasks、Tasks Rude、Tasks Trace 的完成证据；当前只承诺到模块级源码导读。
6. **Tiny RCU 单 CPU 原理与源码实现**：解释跨 CPU 汇聚为何消失以及安全边界怎样保留，再沿二级指针队列、QS 和 softirq 闭合逐函数实现；由 ARM 中断状态保存解释队列互斥，最后核对配置与构建证据。
7. **对象生命周期、工程应用、诊断与选择**：收束 kref 组合、应用模板、Sparse/Lockdep、调试验证、内存序与选型边界。

书内源码结论的固定基线是 NXP `linux-imx` 的 `lf-6.12.20-2.0.0`，对应 Linux 6.12.20 和提交 `dfaf2136deb2af2e60b994421281ba42f1c087e0`；每期实际知识仓库快照另见该期 `publication.json`。
