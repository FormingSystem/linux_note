---
id: atlas.maps.linux_system
title: "Linux系统与驱动知识地图"
kind: track
status: maintained
domains:
  - navigation
  - linux
  - driver
---

# 第1章\_Linux系统与驱动知识地图

阅读前可先打开[知识库专题阅读与评审地图](knowledge_review_map.md)，确认目标专题或章节处于 🔴 **未校正**、🟡 **人工评审中** 还是 🟢 **评审完成**。本页只解释知识关系，不重复维护评审状态。

正文主入口按[Linux 工程基础组件](../../knowledge/linux_basics/大纲.md)、[U-Boot](../../knowledge/uboot/大纲.md)、[Kernel](../../knowledge/kernel/大纲.md)组织。下面把这三个入口放回知识关系中：构建工具产生文件，芯片复位与前级固件准备 U-Boot 的进入条件，U-Boot 再准备内核入口，内核运行后提供服务。目录顺序是学习路线，不把构建工具误画成启动后的执行阶段。

## 1.1\_全局关系

```text
计算机与操作系统基础
        ↓
Linux 内核结构、模块与数据结构
        ↓
同步和异步机制、对象生命周期与 I/O
        ↓
中断、设备模型和驱动框架
        ↓
字符设备、GPIO、设备树、Platform、Input
        ↓
具体 SoC 平台、实验、调试与源码证据

构建：Buildroot 可组织工具链、内核及根文件系统等产物
启动示例：芯片复位与 ROM → 平台所需的内存准备及固件交接
          → U-Boot 接管并准备内核 → 内核初始化并挂载根文件系统 → 启动用户空间
```

上方知识解释后续机制成立的原因，后续材料展示机制如何组合。平台和实验用于验证，不反向替代通用原理。构建在开发环境中产生文件；启动在目标机器上使用这些文件，Buildroot 不会作为内核之后的运行阶段执行。这里的 U-Boot 链路是嵌入式平台示例，具体启动方案仍取决于平台。

## 1.2\_基础与内核骨架

- [宏内核和微内核](../../knowledge/foundations/operating_systems/concepts/宏内核和微内核.md)：理解内核组织方式。
- [Linux 内核概貌：从读取一份文件开始](../../knowledge/kernel/architecture/kernel_composition/linux内核概貌.md#1.1_先让程序读到几个字)：运行短读取程序，由结果建立应用、内核、缓存和设备的关系。
- [Linux 源码树：从问题找到文件](../../knowledge/kernel/architecture/source_tree/Linux_kernel_目录结构说明.md#1.1_先区分源码目录与正在运行的系统)：按问题定位职责，区分源码、配置、构建产物和运行系统。初学者依照 [内核学习路线](../tracks/linux_kernel_track.md#1.2_第一阶段_内核边界与源码定位)连续读这两篇。
- [内核模块构建与部署](../../engineering/build/kernel_modules/大纲.md#1.1_四章怎样连起来)：先完成目标身份、Hello 构建、文件组织与装载排错，再进入[模块与设备节点](../../knowledge/kernel/architecture/modules_and_device_nodes/Linux_内核模块与设备节点操作入门.md)。
- 《奔跑吧 Linux 内核》相关编排已归入[电子书目录](../../publications/books/running_linux_kernel/README.md)；其中的数据结构章节可作为知识正文的辅助阅读材料。

## 1.3\_通用机制

| 机制 | 解决的问题 | 当前入口 |
| --- | --- | --- |
| 数据结构 | 怎样在对象地址、成员关系、同步与查找代价之间做选择 | [Linux 双向循环链表](../../knowledge/kernel/data_structures/单链表_linked_list/大纲.md#1.1_从一组任务走到容器选择)、[哈希表](../../knowledge/kernel/data_structures/哈希表_Hash_Table/大纲.md#1.1_沿问题增加约束)、[树结构完整路线](../../knowledge/kernel/data_structures/红黑树_rb-tree/大纲.md#1.1_沿问题进入现有章节)，其中[Maple 撤销周期](../../knowledge/kernel/data_structures/红黑树_rb-tree/P42_撤销映射中的两棵Maple树.md#42.3_沿S0到S5观察职责转移)连接索引与对象退出 |
| 同步和异步机制 | 如何约束并发状态，并让事件跨上下文或时间继续推进 | [总纲](../../knowledge/kernel/synchronization_and_asynchrony/大纲.md)、[同步机制](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/大纲.md)、[异步机制](../../knowledge/kernel/synchronization_and_asynchrony/asynchrony/大纲.md) |
| 生命周期 | 谁保证地址有效，谁持有对象，何时允许业务与资源退出 | [kref因果阅读地图](../../knowledge/kernel/object_lifetime/kref/大纲.md#第1章_kref_引用计数机制章节大纲)、[框架对象边界](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.9_本章检查清单)、[引用观察实验](../../knowledge/kernel/object_lifetime/kref/大纲.md#1.15_源码阅读实验)、[工程场景选择](../../knowledge/kernel/object_lifetime/kref/P13_工程模板.md#13.9_本章模板总表)、[最终责任验收](../../knowledge/kernel/object_lifetime/kref/P15_最终验收标准.md#15.8_最终代码模板验收)、[固定源码索引](../../research/source_reading/kref/navigation/P01_Linux_6.12_kref源码阅读索引.md#1.2_按问题进入已落地证据)、[devres资源账本](../../knowledge/kernel/object_lifetime/devres/大纲.md#1.1_从退出责任进入资源接口) |
| I/O 模型 | 用户进程如何等待设备事件并完成数据传输 | [poll 与 epoll](../../knowledge/kernel/io_model/blocking_io/大纲.md)、[VFS I/O 数据路径](../../knowledge/kernel/subsystems/vfs/P14_VFS_read_write分派.md) |
| 错误处理 | 如何在指针返回值中表达错误 | [错误指针专题](../../knowledge/kernel/error_handling/error_pointer/大纲.md#1.1_四次认识变化) |

## 1.4\_子系统与驱动模型

- [中断的定位与演化](../../knowledge/kernel/synchronization_and_asynchrony/asynchrony/interrupts/P01_中断的定位与演化.md)解释硬件事件进入 Linux 后的处理链。
- [VFS 子系统](../../knowledge/kernel/subsystems/vfs/大纲.md)完整解释文件系统注册、挂载、路径、打开文件、I/O、缓存和对象回收；字符设备只是其特殊文件交叉分支之一。
- [设备模型抽象机制与 Driver Core 状态拓扑](../../knowledge/kernel/device_model/大纲.md)解释 kobject、device、driver、bus 与 class 的关系，以及注册、匹配和生命周期状态机。
- [class 与 sysfs](../../knowledge/kernel/device_model/class_sysfs/大纲.md#1.1_从分类观察到可控数据入口)通过分类实例和属性控制模块，把功能视图、字符分派、节点发布及业务同步分开观察。
- [驱动框架入门](../../knowledge/kernel/drivers/fundamentals/framework_model/大纲.md#1.1_四个问题怎样接起来)从多实例引出对象关系、绑定周期、sysfs 属性与 misc 字符入口，配套完整模块和固定版本源码。
- [文件操作教材](../../knowledge/kernel/drivers/file_operations/大纲.md#1.1_沿对象寿命逐步增加约束)在 misc 与字符读写之后，通过打开引用、迭代请求及只读映射连接 VFS 的文件和内存模型。
- [字符设备最小模型](../../knowledge/kernel/drivers/character_device/P01_字符设备最小模型.md)解释设备号、`cdev`、VFS 与文件操作如何形成用户入口。
- [GPIO 专题](../../knowledge/kernel/drivers/gpio/大纲.md)从连接抽象、状态机和源码实现连接控制器、消费者、设备树与中断。
- [旧式平台设备与资源机制](../../knowledge/kernel/drivers/device_tree/设备树+platform开发/P01_旧式平台设备与资源机制.md)进入 Platform 与设备树匹配。
- [Input 子系统起点](../../knowledge/kernel/drivers/input/P01_从硬件样本到统一输入事件.md)从问题出发建立完整输入事件流水线。

## 1.5\_系统启动与构建

启动与构建需要两种阅读顺序。追踪目标机开机时，先分清 Arm 架构、处理器核与 SoC 的启动职责，再看前级怎样进入 U-Boot，最后看 U-Boot 如何交给内核。准备可启动系统时，还要学习 Buildroot 如何组织根文件系统及其他构建产物。下面按这两项任务给入口，不能把文件排列顺序理解成运行时调用链：

1. [U-Boot 十九章学习大纲](../../knowledge/uboot/大纲.md#1.1_从可执行条件走到完整命令周期)：从[硬件与软件对象关系](../../knowledge/uboot/P01_上电以后谁让第一条指令运行.md#1.2_沿一块开发板把硬件与软件分开)进入 i.MX6ULL 的 ROM/DCD 与 RK3566 的固件交接，再学习 U-Boot 自身实现；[书籍启动导读](../../publications/books/running_linux_kernel/P04_uboot启动流程说明.md)作为出版路线补充。
2. [内核引导和初始化](../../publications/books/running_linux_kernel/P03_内核引导和初始化.md)。
3. [Buildroot 从手工拼系统到可重复的构建输入](../../knowledge/linux_basics/buildroot/P01_从手工拼系统到可重复的构建输入.md)。
4. [从安装目录到可验证的根文件系统](../../knowledge/linux_basics/buildroot/P05_从安装目录到可验证的根文件系统.md)。

## 1.6\_平台与证据

- 平台实现记录：[i.MX6ULL 移植](../../platforms/arm/nxp/imx6ull/porting/大纲.md)、[RK3566 Linux SDK 编译](../../platforms/arm/rockchip/rk3566/environment/P01_从SDK归档到可追溯构建环境.md)。
- 启动源码证据：[U-Boot 模块总索引](../../research/source_reading/uboot/navigation/README.md#1.1_从读者问题选择模块)区分上游通用实现与[厂商镜像、装载和交接](../../research/source_reading/uboot/navigation/P12_厂商镜像与启动交接导读.md#12.1_先固定来源再解释同名配置)，固定源码、已有产物观察与实板执行各自说明证明范围。
- 开发者从[初始化时序](../../knowledge/uboot/P11_外设初始化怎样嵌入启动时序.md)进入驱动、协议与构建实验；接收方从[环境到内核参数](../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md#19.3_处理器传地址以后Linux怎样把参数取进来)进入 Linux 的配置和分派。前者解释固件怎样形成有效输入，后者解释内核怎样消费它。
- 外部规范与芯片资料：[Arm、GIC、RK3588 与 i.MX6ULL 版本选择](../../reference/external_resources/arm/README.md#1.4_版本选择与阅读顺序)。该入口提供原始资料身份和取得方式，不替代通用机制正文或平台实现记录。
- GIC 硬件学习：[GICv3 物理中断专题](../../platforms/arm/architecture/gic/大纲.md#1.2_因果阅读地图)。主线为 GIC-600 r1p6 和 GICv3.0，可按[目标编码、挂起状态和消息中断的变化](../../platforms/arm/architecture/gic/大纲.md#1.2.3_沿着限制条件看特性怎样演变)选读。GICv2 只在需要比较时引入，无须先学 GICv4。Linux IRQ 管理另见内核专题。
- 最小验证实验：[i.MX6ULL 驱动实验](../../labs/platforms/nxp/imx6ull/drivers)。
- 调查材料入口：[调查目录说明](../../research/investigations/README.md)。
- 版本化并发源码入口：[锁](../../research/source_reading/locking/navigation/P01_Linux_6.12_锁源码总阅读索引.md#1.6_建议阅读顺序)、[序列计数器](../../research/source_reading/sequence_counters/navigation/P01_Linux_6.12_序列计数器源码总阅读索引.md#1.5_建议阅读顺序)、[等待与完成量](../../research/source_reading/waiting_notification/navigation/P01_Linux_6.12_等待与完成量源码总阅读索引.md#1.5_建议阅读顺序)、[工作队列](../../research/source_reading/workqueue/navigation/P01_Linux_6.12_工作队列源码总阅读索引.md#1.6_建议阅读顺序)、[Lockdep](../../research/source_reading/lockdep/navigation/P01_Linux_6.12_Lockdep源码导读.md#1.6_建议阅读顺序)、[RCU](../../research/source_reading/rcu/navigation/P01_Linux_6.12_RCU源码总阅读索引.md#1.6_建议的源码阅读顺序)。
- 跨职责聚焦阅读：[RCU MarkBook](../../markbook/topics/rcu/README.md#1.2_发行入口)把稳定正文、版本源码和实验编排进同一月度快照；它只改变阅读界面，不改变各层实现所有权。

用户态设备管理从[事件与策略](../../knowledge/system_software/P01_设备事件与用户态策略.md#1.1_定义与分层位置)进入，跨层验证见[设备接口与应用访问](../../knowledge/kernel/object_lifetime/devres/P03_驱动资源与用户态访问的协作.md#3.4_用同一个只读设备追踪发布和打开)。

学习时应先从通用文档形成模型，再用平台记录确认差异，用实验确认行为，最后以特定版本源码材料解释实现细节。
