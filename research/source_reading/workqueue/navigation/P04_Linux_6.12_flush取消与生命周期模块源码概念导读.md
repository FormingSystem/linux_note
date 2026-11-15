---
id: research.source_reading.workqueue.linux_6_12_flush_cancel_lifecycle_navigation
title: "Linux 6.12 flush、取消与生命周期模块源码概念导读"
kind: source
status: evolving
domains: [linux, kernel, source_reading]
topics: [asynchrony, workqueue, flush, cancel, lifecycle, source_reading]
source_project: linux
source_version: "6.12.20"
---

# 第4章\_Linux\_6.12\_flush取消与生命周期模块源码概念导读

## 4.1\_模块问题

本章区分四个结论：指定 work 的目标执行实例结束、workqueue 某个颜色代际结束、pending work 被取消、workqueue 不再接受外部提交并可销毁。它们由不同状态证明，不能都简称“清空”。

采样设备停止时，调用者关心的是旧回调何时不再访问对象；在线配置切换时，它可能只想等待此前提交的处理完成，允许新记录继续到达。两种需求不同，因此不能用“队列现在为空”作共同答案。本模块落实知识侧 S8 的完成证明，沿连接计数、完成量与入口停止协议分别追踪。

## 4.2\_三类完成证明

| 目标 | 核心状态 | 等待对象 |
| --- | --- | --- |
| 单 work flush | 目标后插入 `wq_barrier`，或连接正在执行 worker | barrier 内 completion |
| workqueue flush | wq/pwq work_color、flush_color、各颜色 in-flight | `wq_flusher.done` |
| cancel sync | 抢 pending/设置 cancel disable，再 flush 执行实例 | work 状态 + barrier |

`drain_workqueue()` 进一步设置 DRAINING，只允许当前队列 work 链式提交，并反复 flush；它比一次 flush 强，却仍需要调用者最终停止业务生产者。

```mermaid
flowchart LR
    F[flush调用者] -->|封存颜色并登记目标| P[pwq.nr_in_flight与flush_color]
    K[完成或取消路径] -->|在pool锁下减少目标计数| P
    P -->|本连接目标归零后减一次| N[wq.nr_pwqs_to_flush]
    N -->|最后一个完成者通知| C[first_flusher.done]
    C -->|等待者恢复并处理后继flush| F
    R[设备停止协议] -->|撤销提交入口并同步来源| Q[外部生产者]
    R -->|另行同步工作| K
```

## 4.3\_颜色汇聚调用链

```text
__flush_workqueue(wq)
  → wq->mutex 下选择 this_flusher.flush_color
  → 推进 wq->work_color
  → flush_workqueue_prep_pwqs()
    → 对有目标颜色 in-flight 的 pwq 设置 flush_color
    → wq->nr_pwqs_to_flush 计数
  → 等待this_flusher.done（完成可能早于等待）
完成/取消路径：最后一个目标pwq归零 → complete first_flusher
被唤醒的first flusher：级联同色/后续/overflow flusher
```

各 pwq 切换 work_color 后，新入账的工作属于后继颜色；与准备遍历并发的提交要按对应连接锁区间判断，不能假定全系统在同一时刻切换。准备阶段先给 nr_pwqs_to_flush 一份哨兵计数，逐个登记非空目标连接，最后才归还哨兵，防止尚未登记完就因前面连接完成而提前通知。实现见[flush 颜色与 barrier](../source_explanations/P03_Linux_6.12_worker_flush与取消源码实现.md#3.4_flush颜色与barrier)。

```mermaid
sequenceDiagram
    autonumber
    participant F as flush调用者
    participant A as pwq0与pool锁
    participant B as pwq1与pool锁
    participant N as wq汇聚计数
    participant C as first_flusher.done
    F->>N: 建立准备期哨兵1
    F->>A: 登记非空目标颜色，切换提交颜色
    F->>N: 为pwq0增加一份
    A->>N: 目标工作已完成，归还pwq0份额
    Note over F,N: 哨兵仍在，不能提前结束
    F->>B: 登记非空目标颜色并切换
    F->>N: 为pwq1增加一份
    F->>N: 遍历结束，归还哨兵
    F->>C: 等待完成
    B->>N: 目标归零，最后一份归还
    N->>C: complete
    C-->>F: 可继续处理flusher链和收尾
```

## 4.4\_cancel调用链

`__cancel_work_sync()` 先以 DISABLE 标志调用 `__cancel_work()`，尝试从 timer/pool 队列抢走 pending 状态；然后在 workqueue online 后调用 `__flush_work(work, true)` 等待正在执行实例，最后按接口恢复 enable。返回时只有在“没有并发重新 enqueue”前提下才保证 work 不 pending/不执行。

[P03 单实例票据模型](../../../../knowledge/kernel/object_lifetime/kref/P03_kref_生命周期状态机.md#%287%29_所有权表要补充失败路径和取消路径)把本次 pending 实例的取消与其外层引用配对；仅在明确停止新提交且不重排的范围内推演。cancel 的返回值不自动归还 kref，也不能概括此前或另一个运行实例的责任。

delayed work 必须用 delayed 专用 cancel，因为 timer 仍可能持有尚未进入 workqueue 的投递责任。

当前运行的一轮与下一轮 pending 可以并存，所以取消 pending 与等待 running 不是互斥分支。普通 cancel_sync 临时增加禁用层，等待后再归还；disable_work_sync 则保留该层，直到匹配 enable。返回布尔值反映是否取消 pending，不能用 false 推断“没有等待回调”，更不能据此决定所有业务引用都应该归还一次。

## 4.5\_destroy与对象生命期

`destroy_workqueue()` 标记 DESTROYING、drain/flush 在途 work、拆除 attrs/pwq/pool 连接并延迟释放 RCU 可见对象。调用前仍必须封住 IRQ、timer、用户入口和其他队列等外部生产者。销毁 wq 也不自动保活嵌入 work 的业务对象。

[kref 一次交付实验](../../../../knowledge/kernel/object_lifetime/kref/P01_kref_要解决什么问题.md#1.16.1_运行一次真实工作交付)给出这个边界的最小调用场景：创建者只提交一次，worker 不重排；私有队列销毁等待回调退出，业务对象则由最后的 kref_put 清理。该实例尚未在目标上运行，不能作为通用 cancel/requeue 协议或动态验证证据。

[kref 清理上下文](../../../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.31_kref_和_release_的关系)进一步限定这类组合：最后 put 可由 worker 自身执行，不能在它触发的 release 中无条件同步等待同一个 work；需要等待的关闭阶段与类型最后清理分开安排。

## 4.6\_依赖检查

workqueue Lockdep map 和 `check_flush_dependency()` 能发现部分 reclaim/flush 依赖；barrier work 使用独立 key 避免 BH 与线程队列假阳性。检查配置关闭、路径未执行或跨对象业务锁未接入时，未告警不构成完整死锁证明。

## 4.7\_复核问题

- 新提交为什么不会无限延长当前 flush color？
- barrier 对 target 提供什么局部顺序，不能证明什么？
- cancel_sync 的注释为什么明确保留“没有 racing enqueues”前提？
- destroy 前应由哪个层次停止所有外部生产者？

总索引：[工作队列源码总阅读索引](P01_Linux_6.12_工作队列源码总阅读索引.md#1.6_建议阅读顺序)。

上一篇：[worker 管理模块源码概念导读](P03_Linux_6.12_worker管理模块源码概念导读.md)。

[P07 完成事件模块](../../../../knowledge/kernel/object_lifetime/kref/P07_handoff_所有权转移模型.md#7.3.5_completion_场景里的引用归属)给出只有一次投递、无重排时的责任结算：取消了 pending 实例由取消者接管预留，否则执行路径归还。wait_for_completion_timeout 返回与 work 退出分别取证，不能把等待超时当作自动撤销。

对象组合应用见[P24删除与排空](../../../../knowledge/kernel/object_lifetime/kref/P24_删除入口与活动排空工程模板.md#24.1_关闭业务不等于回收所有对象)：关门覆盖全部实际投递后，借用worker的退出由同步取消保证，队列销毁与对象最后归还分别发生。该完整模块不改变本页工作队列原语契约，也未提供真实硬件退出证据。
[P35工作实验](../../../../knowledge/kernel/object_lifetime/kref/P35_工作交付与关闭窗口实验.md#35.1_候选份额不等于已经交付)沿六条单实例账本轨迹及分享/转交、管理者借用两个完整模块，区分取消者接管与worker消费，并用提前解锁反例检验关门覆盖实际投递。该实验只新增宿主重跑记录，不改本模块的cancel契约或上游实现，也不把顺序替身称为真实调度证据。
