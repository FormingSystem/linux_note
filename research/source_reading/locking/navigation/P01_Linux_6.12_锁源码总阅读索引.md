---
id: research.source_reading.locking.linux_6_12_source_index
title: "Linux 6.12 锁源码总阅读索引"
kind: source
status: evolving
domains: [linux, kernel, source_reading]
topics: [synchronization, locking, source_reading]
source_project: linux
source_version: "6.12.20"
---

# 第1章\_Linux\_6.12\_锁源码总阅读索引

## 1.1\_版本边界与阅读任务

本专题固定到 NXP `linux-imx` 发布标签 `lf-6.12.20-2.0.0` 解引用后的提交 `dfaf2136deb2af2e60b994421281ba42f1c087e0`，顶层版本为 Linux 6.12.20。开发工作树可以包含本地实验提交；本文所有函数和行号仍以固定发布提交为准，不把本地分支头作为技术证据。

仓库既有配置核验记录为：`CONFIG_SMP`未启用，`CONFIG_PREEMPT_NONE=y`、`CONFIG_TINY_RCU=y`，未启用mutex/rwsem owner spinning。该记录属于历史配置证据；本次重构时标准工作树不可访问，没有重新核验当前`.config`。正文介绍SMP、owner spinning及实时分支依据固定发布提交的源码条件，不代表读者当前构建选择它们，更不代表已在目标运行。源码身份与各次核验边界见[Linux源码基线](../../linux/SOURCE_BASELINE.md)。

跨版本因果模型先读[锁机制专题](../../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/大纲.md#1.1_专题定位)。本目录只回答 Linux 6.12.20 把锁状态放在哪里、哪些函数读写、慢路径怎样通信。

## 1.2\_源码文件地图

同样写作spin_lock，目标内核可能选择不同的类型、包装与架构实现；可睡锁也可能按配置包含或省略owner spinning。先沿类型头确定这一份对象实际含有什么，再沿公共包装找到所选操作，最后进入真正读写锁字或排队状态的实现。下面的文件地图标明每层负责回答的问题，不表示这些文件在所有配置中都会同时执行。

| 分支 | 文件 | 职责 |
| --- | --- | --- |
| spinlock | [`include/linux/spinlock_types.h`](../../linux/include/linux/spinlock_types.h) | 普通与 RT 配置下 `spinlock_t` 类型映射 |
| spinlock | [`include/linux/spinlock.h`](../../linux/include/linux/spinlock.h) | 公共包装、raw 路径与架构边界 |
| spinlock | `arch/arm/include/asm/spinlock.h` 及选定实现 | ARM 架构原子锁实现；结论限 ARM/配置 |
| mutex | [`include/linux/mutex_types.h`](../../linux/include/linux/mutex_types.h)、[`kernel/locking/mutex.c`](../../linux/kernel/locking/mutex.c) | owner/wait list、乐观自旋、慢路径与 handoff |
| rwsem | [`include/linux/rwsem.h`](../../linux/include/linux/rwsem.h)、[`kernel/locking/rwsem.c`](../../linux/kernel/locking/rwsem.c) | count/owner、读写 waiter、批量读唤醒 |
| RT 边界 | `kernel/locking/spinlock_rt.c`、`kernel/locking/rtmutex.c` | PREEMPT_RT 下普通 spin/mutex 基础；本轮只标边界 |

## 1.3\_三条实现分支

```mermaid
flowchart TD
    A["记录执行上下文、等待方式与构建配置"] -->|先核对普通锁的类型映射| S["spinlock分支"]
    A -->|可睡的独占访问| M["mutex分支"]
    A -->|可睡的多读单写访问| R["rwsem分支"]
    S -->|沿本地约束找到所选入口| S1["P02包装、raw、IRQ与架构边界"]
    M -->|追踪所有者和排队进度| M1["P03 owner、OSQ、waiter与handoff"]
    R -->|追踪读份额与写者资格| R1["P03 count、读写waiter与mark_wake"]
    S1 -->|非RT且选中相应SMP架构路径| I1["include/linux包装与arch/arm实现"]
    M1 -->|按配置进入具体函数| I2["kernel/locking/mutex.c实现"]
    R1 -->|按配置进入具体字段与函数| I3["include/linux/rwsem.h与kernel/locking/rwsem.c"]
```

- [spinlock 模块源码概念导读](P02_Linux_6.12_spinlock模块源码概念导读.md#2.1_模块问题与配置边界)
- [mutex 与 rwsem 模块源码概念导读](P03_Linux_6.12_mutex与rwsem模块源码概念导读.md#3.1_模块问题与职责拆分)
- [spinlock 包装与 raw 路径源码实现](../source_explanations/include/linux/spinlock.h.md#1.2_源码符号覆盖账本)
- [spinlock_types.h 类型与配置](../source_explanations/include/linux/spinlock_types.h.md#1.2_spinlock_t的配置映射)
- [spinlock_api_smp.h 上下文与获取释放](../source_explanations/include/linux/spinlock_api_smp.h.md#1.2_普通获取和释放的顺序)
- [ARM spinlock.h 票号与事件](../source_explanations/arch/arm/include/asm/spinlock.h.md#1.2_取得票号不等于已经进入)
- [mutex 慢路径源码实现](../source_explanations/kernel/locking/mutex.c.md#1.2_源码符号覆盖账本)
- [rwsem 慢路径源码实现](../source_explanations/kernel/locking/rwsem.c.md#1.2_状态地址与统一阶段)
- [rwsem 对象布局与观察边界](../source_explanations/include/linux/rwsem.h.md#1.2_非RT对象的状态落点)

## 1.4\_状态所有权总表

选定非RT实现后，再区分哪些状态承担资格、哪些只帮助等待。raw锁字决定架构自旋者能否进入；mutex把任务指针与等待标志结合；rwsem用count汇总持有份额和等待条件，owner另供自旋与诊断使用。等待链表还记录谁可以被唤醒，不能用owner字段替代。以下是导航摘要，字段的配置条件、写入时机和完整操作周期分别由模块导读与唯一实现讲解展开。

| 状态 | 地址 | 正常写入者 | 后续读取者 |
| --- | --- | --- | --- |
| raw 锁字 | `raw_spinlock_t.raw_lock` | arch lock/unlock | 竞争 CPU |
| mutex 所有者/标志 | `mutex.owner` | trylock、handoff、unlock | 快路径与慢路径 |
| mutex waiter | 锁对象的 `mutex.wait_list`链头与等待任务栈上的 `mutex_waiter` | `wait_lock` 下慢路径 | unlock 选择首 waiter |
| rwsem 持有/等待编码 | `rw_semaphore.count` | down/up 与 mark-wake | 所有读写竞争者 |
| rwsem owner | `rw_semaphore.owner` | 读写取得/释放路径 | 乐观自旋与诊断 |
| rwsem waiter | 锁对象的 `rw_semaphore.wait_list`链头与等待任务栈上的 `rwsem_waiter` | `wait_lock` 下慢路径 | wake 选择写者或读者批次 |

## 1.5\_配置与证明边界

类型头显示 `CONFIG_PREEMPT_RT` 下普通 `spinlock_t` 映射到 `rt_mutex_base`，非 RT 才内嵌 raw spinlock。既有非RT配置记录不能提供RT运行证据，因此本专题只通过同一提交的条件编译源码解释该替代关系，不宣称做过 RT 运行验证。Lockdep 状态只证明已配置、已接入且已执行路径的锁协议，单独进入[Lockdep 源码导读](../../lockdep/navigation/P01_Linux_6.12_Lockdep源码导读.md#1.1_基线与阅读目标)。

## 1.6\_建议阅读顺序

1. 从知识正文[锁的统一状态与通信周期](../../../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P03_锁的统一状态与通信周期.md#3.4_S0到S7的完整周期)写出当前锁的 S0～S7。
2. 不可睡路径进入 P02，先看 `spinlock_t` 配置映射，再看包装层和架构边界。
3. 可睡排他进入 P03 mutex 分支，依次看 owner flags、OSQ、wait list、schedule 和 unlock handoff。
4. 多读单写进入 P03 rwsem 分支，依次看 count/owner、waiter type、read/write slowpath 和 `rwsem_mark_wake()`。
5. 需要具体字段或函数体时，按1.3的上游路径入口进入 source_explanations：类型、公共包装、通用raw API、ARM映射和可睡慢路径分别承担独立阅读任务。

## 1.7\_复核问题

- 为什么关闭本地 IRQ 和取得跨 CPU 锁是两个状态动作？
- mutex 的 WAITERS、HANDOFF、PICKUP 分别连接哪个阶段？
- rwsem 为什么必须同时保存 count、owner 和混合 waiter 队列？
- 一份已核验配置能选择哪些分支，它与源码阅读、实际运行各能证明什么？PREEMPT_RT结论来自哪层证据？

下一篇：[spinlock 模块源码概念导读](P02_Linux_6.12_spinlock模块源码概念导读.md)。

## 1.8\_执行路径先修与锁类别规则

[执行路径先修](../../../../knowledge/kernel/synchronization_and_asynchrony/P01_同一对象的多条执行路径.md#1.5_先辨认当前路径再选择接口)先区分访问协议和等待方式。固定提交[Documentation/locking/locktypes.rst](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/Documentation/locking/locktypes.rst)的Lock categories、CPU local locks和raw_spinlock_t and spinlock_t章节用于核对可睡上下文、本地约束不能排除远端、实时配置改变普通锁语义。kernel/Kconfig.locks中两种owner spinning都依赖SMP与ARCH_SUPPORTS_ATOMIC_RMW；既有非SMP配置记录不满足前者。这里引用文档及配置契约，不新增宏体或函数体展开；具体实现仍从1.3中的唯一入口进入。
