---
id: platforms.arm.gic.its_translation_and_commands
title: "设备事件身份与ITS实现映射"
kind: concept
status: evolving
domains:
  - arm
  - gic
---

# 第15章\_设备事件身份与ITS实现映射

## 15.1\_两个设备都发事件0\_怎样区分

上一章把低延迟业务放在网卡的队列 3，交给 PE1 处理。现在给这块网卡分配设备号 5，再接入设备 6。假定两台设备各自用队列号给事件编号。先让它们的队列 0 都有工作。两台设备向同一个消息入口写入的都是 0。只看写入地址和数据，接收端能知道该通知哪个驱动吗？

可以要求设备改写全系统分配的中断号。这样一来，发消息的设备得知道全局编号，系统还要限制它能向哪些接收者请求哪些中断。假如保留设备自己的编号，新接入的设备就可以继续从 0 开始。代价是接收端要能认出写入者，还得有人记录 **哪台设备的哪个事件，对应哪一个中断，交给谁**。

在采用 **中断翻译服务（Interrupt Translation Service，ITS）** 的系统里，这份对应关系由软件事先安排，ITS 硬件在消息到来时查找。软件要为映射准备存储，还要保证变更已经生效，才让设备依赖新映射。先固定映射，看这个入口怎样处理两笔写入。

## 15.2\_设备消息怎样进入ITS\_翻译功能怎样接入GIC

设备写入 `GITS_TRANSLATER`（ITS Translation Register，ITS 翻译寄存器）的数据是 **事件标识（Event Identifier，EventID）**。互连还须让 ITS 取得 **设备标识（Device Identifier，DeviceID）**。这个身份必须唯一、不能被其他写入者冒用，且要与软件给相应 ITS 命令使用的设备身份一致。

现在 ITS 可以分别查找 `(5, 0)` 和 `(6, 0)`。假定两台设备都已登记，只有设备 5 的事件 0 建立了映射。第一笔写入能提出中断请求，设备 6 发来的 0 却会被忽略。若设备 6 能冒用设备号 5，查表就会命中另一台设备的映射。**事件值可以由设备提供，来路身份必须由系统保证可信。**

接着让两台设备的队列 7 各完成一项工作。假定两台设备的事件范围都是 0～7，软件已经为这两条队列建立下列映射。**集合（Collection）** 把一组物理 LPI 关联到一个目标再分发器（Redistributor，RD）。表中的编号都是示例值。

| 写入同一 ITS 的事件值 | 系统提供的设备号 | ITS 查得的物理中断号（INTID） | 集合 | 集合指向的接收者 |
| --- | --- | --- | --- | --- |
| 7 | 5 | 9001 | 2 | RD1 → PE1 |
| 7 | 6 | 9002 | 3 | RD0 → PE0 |

沿第一行走，设备号 5 先选出设备 5 的映射，事件 7 再选出 9001 和集合 2，集合 2 指向 RD1。换到第二行，设备号 6 选中另一组映射，事件值同样是 7，最后 PE0 确认时读到的却是 9002。即便两个目标相同，这两对设备号、事件号也不能共用一个物理 LPI 编号。

用[上一章的算法](P14_从消息请求到内存中的中断状态.md#14.4_用一个编号实际计算表项位置)验算。9001、9002 的配置字节偏移分别为 809、810。两个挂起位的字节偏移恰好都是 1125，前者在 RD1 挂起表的 bit 1，后者在 RD0 挂起表的 bit 2。只看写入值 7，连该查谁的挂起表都无从判断。

回到上一章的队列 3。设备 5 的事件 3 对应物理 LPI 9000，它和该设备的 9001 可以共用集合 2。以下把集合 2 指向的接收者 PE1 叫作甲。

| 谁在什么时刻行动 | 这一步提供什么 |
| --- | --- |
| 软件事先配置 | 建立 `(5, 3) → LPI 9000、集合 2`，并让集合 2 指向甲 |
| 设备 5 发出写事务 | 向选定 ITS 的消息入口写入事件值 3，互连按集成约定提供身份 5 |
| ITS 硬件翻译 | 根据 5 和 3 查到 9000、集合 2，再由集合 2 找到甲 |
| 甲的再分发器接收 | 按[上一章](P14_从消息请求到内存中的中断状态.md#14.2_确认LPI后_为什么仍要结束优先级)的规则维护 9000 的挂起状态 |

设备没有在这次消息里写入 9000、集合 2 或甲。下面的原图只画出了这次 **内存映射输入输出（Memory-mapped I/O，MMIO）** 的数据字段。

![GITS_TRANSLATER 原位布局](../../../../assets/images/gic/registers/gits_translater_layout.png)

> 原图来源：[Arm IHI0069 H.b](https://developer.arm.com/documentation/ihi0069/hb)，12.19.12 “GITS_TRANSLATER, ITS Translation Register”，Field descriptions，印刷页 12-846。图没有独立图号；访问表在 12-847。下面为原字段和访问条件的 **中文对照**。

| 原图位置或接口属性 | 手册定义及当前读法 |
| --- | --- |
| [31:0] EventID | 待翻译的事件编号；完整 32 位均属于这一字段，没有 DeviceID 子字段，也没有 INTID 子字段 |
| 32 位，WO（Write-only，只写） | 写入发起翻译请求。硬件还必须支持对 [15:0] 的 16 位写入，此时 [31:16] 按 0 写入。软件不能靠读回这个寄存器确认翻译结果 |
| ITS 翻译页 + 0x0040 | 翻译页位于 ITS 基址 + 0x10000，合成地址为 ITS 基址 + 0x10040；不能漏掉翻译页偏移 |
| 实现支持的 EventID 位数 | 由 `GITS_TYPER.ID_bits` 报告。超过这段宽度的非零位可能被忽略，也可能导致整个写入被忽略 |
| 设备自己的事件范围 | 软件用设备映射命令（Map device，MAPD）约定事件范围。用有效事件值核对这一范围。超出设备范围或范围内没有事件映射时，写入被忽略 |
| 其他忽略条件 | ITS 未启用、DeviceID 越界，或该设备没有映射到自己的翻译表 |

**硬件位宽和设备范围为什么要分开看？** 假定 ITS 支持 16 位 EventID，设备 5 只登记了 0～7，事件 3 已映射。写入 8 时，8 完全放得进 16 位，但它超出设备 5 的范围，这次写入被忽略。写入 `0x00010003` 时，bit 16 已超出硬件位宽。实现可以忽略整笔写入，也可以忽略不支持的高位，后一种情况下有效值为 3，仍可能命中刚才的映射。软件不能依赖自动截断。这里比较的是架构允许的结果，未规定硬件检查顺序。

控制寄存器从选定 ITS 的基址开始。设备使用的翻译页另隔 64 KiB，因此同样是页内偏移 0x40，落到控制页和翻译页会是两个不同地址。设备能访问哪一个，还取决于芯片的地址路由与权限。各字段和 MAPD 参数见[第 16.4 节](P16_ITS翻译表_命令队列与完成.md#16.4_初始化与创建一个映射的完整职责)。

> 消息身份与写入条件见 [IHI0069 H.b](https://developer.arm.com/documentation/ihi0069/hb) §5.2（含 §5.2.10 的物理 INTID 映射限制）、§5.3.10、§12.18、§12.19.12～12.19.13，以及 [消息指南 102923，1.0-01](https://developer.arm.com/documentation/102923/0100) 第 4 章（PDF 第 11～12 页）。

### 15.2.1\_把消息翻译放回完整硬件关系

从图左下角的设备 5 开始。沿着写入事件 3 的路径找到 ITS，集合 2 选中的甲在这张两核示例图中是 PE1。指向 PE0 的支路用来对照另一种目标选择，一笔消息只沿已选定的分支继续。

外框中的 **中断路由基础设施（Interrupt Routing Infrastructure，IRI）** 包括 Distributor、各 Redistributor 和可选的 ITS。两个 PE 各有一份逻辑 Redistributor，也各有自己的 CPU Interface，后者在 IRI 外。

![带 ITS 的 GICv3 逻辑组织，SPI 与 SGI 经 Distributor 路由，PPI 走本地，LPI 经 ITS 选定目标](../../../../assets/images/gic/gicv3_its_iri_delivery.svg)

若接收条件满足，PE1 进入中断处理程序，读 IAR 得到 9000。软件根据事先登记的对应关系找到设备 5 的队列 3，再读完成记录。即使这时已经有三个包在等，IAR 返回的仍是 9000。设备写的 3 是事件号，碰巧与包数相同。

再看另外三类来源。**共享外设中断（Shared Peripheral Interrupt，SPI）** 由 Distributor 路由，**私有外设中断（Private Peripheral Interrupt，PPI）** 的信号从本地来源进入。PE0 执行侧写 `ICC_SGI1R_EL1` 发出的 **软件产生中断（Software Generated Interrupt，SGI）** 经 Distributor 分发，详见[第三章的发送路径](P03_多核角色与架构编程接口.md#3.3.4_SGI的发送侧和接收侧都要画出来)。这三条路径都无须经过 ITS。

还存在 **直接 LPI（Direct LPI）** 的实现选择：设备使用 Redistributor 的直接 LPI 接口，不经过 ITS 翻译。在本专题的 GICv3 范围内，实现若支持 LPI，应在直接接口与 ITS 翻译这两种机制中选择一种，不能把它们随意叠成两个同时必需的步骤。RK3588 的本章主线采用 ITS，直接接口只用于理解规范为什么还画了“没有 ITS”的另一幅逻辑图。

> 图与正文依据：[规范 IHI0069 H.b](https://developer.arm.com/documentation/ihi0069/hb)，3.1，图 3-1、图 3-2 GIC logical partitioning with an ITS、图 3-3 GIC logical partitioning without an ITS（3-42～3-44）。本图重绘逻辑分工；ITS 与 Redistributor 的实际通信机制由实现决定，不能把图上的相邻位置或一根箭头解释为具体芯片布线。

## 15.3\_RK3588框图中的功能块与电源域

到 GIC-600 r1p6 的产品图里去找甲，却会发现 ITS 的翻译结果送往 Distributor。为什么没有直接连到标为 Redistributor 的块？把一条请求按实际保存的状态拆开就清楚了。

| 架构中已建立的职责 | GIC-600 r1p6 的载体 | 该载体的输入、状态和输出 |
| --- | --- | --- |
| ITS 的事件翻译与命令执行 | ITS 物理块；配置可以具有多个实例 | 接收带设备身份的 TRANSLATER 写入；使用映射表及翻译缓存；向 Distributor 发送已翻译的 LPI 与目标，处理管理命令及其完成交互 |
| 目标逻辑 Redistributor 的 LPI 接收、配置与挂起维护 | Distributor 内的集中 LPI 功能、缓存及逐 PE 控制页 | 接收 ITS 的翻译结果，依据目标 PE 的启用状态及共享 LPI 配置维护挂起；通过相应 PPI block 交付目标核；LPI 表内存访问也由 Distributor 发起 |
| 各 PE 的 SGI/PPI 配置、Pending 和 Active | 产品 Redistributor 物理块，即 PPI block 中按 PE 区分的功能 | 保存逐 PE 的 SGI/PPI 编程状态，监测本地 PPI 输入；把这些来源与 Distributor 送来的候选中断一起排序，再通过核侧接口交付 |
| 每 PE 的确认与运行优先级 | 各 PE 内的 CPU Interface | 接收该 PE 的候选中断；本 PE 执行 IAR、EOIR 等访问，接口通过核侧协议反馈相应状态变化 |

沿着设备消息回看 DeviceID 的来路。GIC-600 r1p6 支持两种传送办法。在常规模式下，设备的事件值随写数据传送，DeviceID 经写地址通道的 AWUSER 边带信号传送。若采用 MSI-64 封装，转换后的 64 位写事务用高 32 位携带 DeviceID，低半部保留事件值。封装改变了互连怎样运输信息，架构寄存器里的 EventID 仍是 32 位。同一个 ITS 不能混用两种方式。仅凭 RK3588 图 11-1 还看不出具体选了哪一种。

到了核侧，GIC Stream 用 `iritdest` 标明下行目标核、用 `icctid` 标明上行消息来自哪个核。Distributor 与 PPI 块之间另外使用块身份。软件配置各 PE 的 GICR 状态时则是靠 MMIO 页地址选择对象。

> 产品端口与身份传送见 [GIC-600 r1p6](https://developer.arm.com/documentation/100336/0106) §1.2、§2.1.1、§2.2.2、§2.3.1（2-34）及 §3.13。AWUSER 和 MSI-64 都须由系统保证身份不能被冒用。

再看 RK3588。TRM V1.0 Part1 §11.2 把 GIC Domain 与 ITS Domain 分别放在 `pd_bus`、`pd_php` 两个 **电源域（Power domain）**。这些名称指平台控制供电的硬件范围。

先认出图中多出的三个功能块：**SPI 汇聚器（SPI Collator）** 接收分散的 SPI 信号并用内部消息送往 Distributor；**唤醒请求块（Wake Request）** 将需要唤醒核的请求提供给平台；**ADB400** 是 Arm 的接口桥产品名，原图用它承载两处 AXI Stream 连接。AXI Stream 是流式事务接口协议名称，这里只需理解桥承载控制器块之间或控制器与核之间的通信，不把它看作新增的中断类型。

图中 Cluster0 有八个 PE。为了跟着同一条消息走完这幅图，先只看一个目标，把这张八核示例图中的 PE3 叫作甲。前面两核图里的 PE1 和这里的 PE3 只是两幅图各自选用的标签，期间没有发过迁移命令。

![RK3588 的八个 PE、一个 GICR 物理块、GICD、两个 ITS 实例及两处 ADB400 桥](../../../../assets/images/gic/gicv3_its_rk3588_domains.svg)

设备 5 的写事务到达所选 ITS。ITS 查出 LPI 9000 和目标甲，经下方的桥把翻译结果送给 GICD。**甲的 LPI 挂起状态由 GICD 内的 LPI 功能维护**，这就解释了产品图上的连接。架构上属于甲的 Redistributor 的另一部分职责，即 SGI/PPI 状态，则由图中的 GICR 物理块承担。两者分别对应哪些寄存器页，可查[第四章的映射](P04_GIC600的物理实现_从逻辑映射到输入输出.md#4.1_从GICv3到GIC600_逻辑角色怎样落到物理块)。

满足条件的 9000 作为候选交给 GICR。它和 PE3 的 SGI/PPI 等候选一起参加选择，胜出后经核侧桥进入 PE3 的 CPU Interface。PE3 读 IAR 确认 9000，反馈沿核侧链路返回，GICD 内相应挂起状态随之更新。设备写事务的响应到得再早，也说明不了 PE3 何时确认，更说明不了驱动何时读完队列。驱动处理后，接收侧还要写 EOIR 下降运行优先级。

右侧灰虚线标出平台管理的两个电源域。图 11-1 在 GICD 与 Wakeup Request 之间用了双箭头表示连接。追到产品端口时，[100336 r1p6 表 2-2](https://developer.arm.com/documentation/100336/0106) 列出的 `ICDW` 是从 Distributor 到 Wake Request 块的输出，不能据双箭头再推断出一条反向请求通道。

图 11-1 只画了一个 ITS 方框，表 11-1 却给出 `its_count=2`。原图把两套实例合画为一种功能。再看 `ppi_count=1` 和 `cpus_per_clsuter_0=8`，八份逻辑 Redistributor 的 SGI/PPI 部分共用一个 PPI 物理块，各自的状态仍按 PE 分开。CPU 共享结构与计数依据见[平台记录](../../rockchip/rk3588/P01_RK3588的GIC-600集成与手册核对.md#1.4.2_一个八核簇与一个PPI块_怎样核对数量)。

假如一次电源切换后 SPI 还能送到 PE3，设备 5 的事件 3 却失效了，先看两条路径在哪里汇合。能够收到 SPI 只验证了它经过的部分，消息路径还多出 ITS 的电源域、桥、入口和翻译表。这些是值得检查的地方，具体故障仍需板上证据。

> 图与正文依据：RK3588 TRM V1.0 Part1（2022-03-09），11.1 表 11-1（PDF 第 1312 页）、11.2 Block Diagram 的图 11-1（PDF 第 1313 页），原件入口见[资料证据表](../../../../reference/external_resources/arm/README.md#1.4.2_型号判断的证据与适用边界)；GIC-600 的功能落点另核对 [100336 r1p6](https://developer.arm.com/documentation/100336/0106) 1.2 Components（1-13）与 2.2 Redistributor（2-29）。这是按原件事实绘制的教学连接图，省略未参与本节推理的端口与存储访问支路。

## 15.4\_同一组功能块可以怎样互连

GIC-600 的 PPI 块和 ITS 都要跟 Distributor 通信。产品集成时，可以让这些消息搭乘现有系统互连，也可以另建专用通路。下面对照 r1p6 的两张产品示例图，不据此推断 RK3588 的选型。

第一种方案借用已有的 **自由流动互连（free-flowing interconnect）**。这里要求事务能继续前进，不因依赖其他事务而长期阻塞，仍允许传播和排队延迟。图中实线为 GIC 协议或中断信号，虚线为编程请求、设备消息写入或内存访问。两类流量共用中间的互连。

![GIC-600 借用现有互连承载 PPI 块和 ITS 与 Distributor 的消息](../../../../assets/images/gic/gicv3_its_gic600_shared.svg)

在图中从 ITS 和两个 PPI 块往下走，三条线先接入现有互连，再从互连右端进入 Distributor。设备侧以 PCIe（PCI Express，高速外设组件互连）为例，根复合体经 SMMU（System Memory Management Unit，系统内存管理单元）接入 ITS。

第二种把 GIC 块间消息放到专用互连，普通编程和内存访问仍走系统互连。下图重绘图 1-2 的这个区别：PPI 块和 ITS 各自直接连到 Distributor 的 GIC 消息链路，不再把这部分通信画成必须绕行普通系统互连。

![GIC-600 的专用消息链路与保留在系统互连上的编程及内存访问](../../../../assets/images/gic/gicv3_its_gic600_dedicated.svg)

| 对照项目 | 图 1-1 对应方案 | 图 1-2 对应方案 |
| --- | --- | --- |
| PPI 块、ITS 与 Distributor 的 GIC 消息 | 通过现有 free-flowing 互连 | 通过分开的 GIC 消息链路 |
| 处理器编程与 GIC 表访问 | 系统互连向 Distributor 的统一编程入口发起访问；D/ITS 也经互连访问表 | 同样保留这两种方向；专用消息链路不取代它们 |
| 中断状态的逻辑归属 | 不变 | 不变；换互连不会把 SPI 变成私有状态 |

两图都把集合表放在外部内存，这一点取决于具体产品。GIC-600 r1p6 的硬件集合数（Hardware Collection Count，HCC）字段 `GITS_TYPER.HCC=0`，集合全部由内存支持。翻译缓存能让 ITS 在命中时少读内存，不能免去软件准备集合表的责任。其他实现还可能在 ITS 内部保存集合。[产品手册](https://developer.arm.com/documentation/100336/0106) §3.10（3-64）、表 4-37（4-144）和 [IHI0069 H.b](https://developer.arm.com/documentation/ihi0069/hb) §5.2.2 给出了这一差别。

### 15.4.1\_同一编程入口怎样读到三个硬件块的状态

让 PE0 上的软件读三次寄存器。假定系统实现了 LPI 和 ITS，已经启用亲和性路由，PE0 对要读的字段有访问权限，互连和各次访问所需的硬件块都已上电并可访问。三次 MMIO 都经系统互连到达 Distributor 的编程从接口，随后地址决定由谁提供读值。设备发送事件另走 `GITS_TRANSLATER` 入口。

最后一次读的是 **GITS_CREADR（ITS Read Register，ITS 读取寄存器）**。这个寄存器报告 ITS 消费软件命令的进度，[第 16.2 节](P16_ITS翻译表_命令队列与完成.md#16.2_为什么用命令队列管理映射)会把它和队列放在一起看。图中把系统互连并入 PE0 与 Distributor 之间的箭头。三次读相互独立，实线跟踪请求，虚线沿原路送回读值。

```mermaid
---
config:
  sequence: {width: 96, actorMargin: 32, diagramMarginX: 12}
---
sequenceDiagram
    autonumber
    participant SW as PE0 软件
    participant D as Distributor
    participant P as PPI 块
    participant I as 指定 ITS
    Note over SW,P: 第一次读，选中 PE 甲的 SGI/PPI 页。
    SW->>+D: 读甲的私有中断<br/>优先级配置
    D->>+P: 按地址读甲的优先级
    P-->>-D: 返回寄存器值
    D-->>-SW: 返回优先级配置
    Note over SW,D: 第二次读，选甲的控制页。
    SW->>+D: 读 GICR_PENDBASER
    D->>D: 读取本块保存的<br/>甲的挂起表描述
    D-->>-SW: 返回表描述
    Note over SW,I: 第三次读，选中指定 ITS 的控制页。
    SW->>+D: 读 GITS_CREADR
    D->>+I: 读取该 ITS 的命令处理进度
    I-->>-D: 返回进度与停滞状态
    D-->>-SW: 传回该寄存器的读值
```

**能读到 Distributor 里的寄存器，就能读到另外两个块的状态吗？**

- 第 1～4 步读甲的私有中断优先级，地址落在 SGI/PPI 页。甲对应的 PPI 块必须已上电。即使电源正常，读值也受安全状态限制。例如 `GICD_CTLR.DS=0` 时，非安全访问读安全中断的优先级字段会得到 0。
- 第 5～7 步读甲的挂起表描述。这个控制页在 Distributor 内，它自己就能回答，无须去内存读取挂起表。本例按 GIC-600 r1p6 手册表 4-21 脚注 v，使用安全访问读取 `GICR_PENDBASER`。
- 第 8～11 步还要访问指定的 ITS。即使前两次读取都成功，若这个 ITS 已断电，读取它就可能触发 `SYN_ITS_OFF` 错误。按产品手册，应先确保该实例的电源控制通道（Q-Channel）处于 `RUN` 状态。

第三次读成功时，软件拿到的是 **命令处理进度**。真正去内存里取命令的是 ITS 硬件，取回的命令也由它执行。Distributor 读取 LPI 表时则使用自己的主接口。这两种读内存的结果都不会作为 PE0 的 IAR 读值返回。

> 权限与电源条件见 [IHI0069 H.b](https://developer.arm.com/documentation/ihi0069/hb) §12.11.21（12-681）和 [GIC-600 r1p6 TRM](https://developer.arm.com/documentation/100336/0106) §3.6.1、表 3-8 的 `SYN_PPI_PWRDWN`（3-77）及 `SYN_ITS_OFF`（3-80）、表 4-21（4-126）。

若把读取改成配置写入，总线写响应只结束这次访问。后续还要按字段含义等 RWP、Quiescent，或按[第 16.3 节](P16_ITS翻译表_命令队列与完成.md#16.3_命令读走了_不等于全部副作用完成)等待指定目标的同步命令。

两幅图还保留了跨芯片接口。图 1-1 接在现有互连上，图 1-2 接在 Distributor 一侧。后者使用产品提供的 16 位 AXI4-Stream GIC 互连。图上的一根线概括一条功能通路，实际消息要区分上下行、目的块和来源块。这两幅图都采用分开的产品块。ITS 与 Distributor 采用 monolithic 组织时还可共享相应 ACE-Lite 端口。

> 两种互连见 [GIC-600 r1p6 TRM](https://developer.arm.com/documentation/100336/0106) §1.2 图 1-1（1-14）、图 1-2（1-15）。编程和存储端口见 §1.4、§2.1.1～2.1.3、§2.2.2、§2.3.1～2.3.3。这些示例不证明 RK3588 使用多芯片配置。

现在让设备 5 继续写入 3，却把这次通知的目标从甲改为乙。该由软件改哪一项？如果甲已经有一次 9000 挂起，那一位会不会跟着过去？

上一篇：[从消息请求到内存中的中断状态](P14_从消息请求到内存中的中断状态.md#14.1_来源越来越多_为什么让设备发送一条消息)

[专题大纲](大纲.md#1.2_因果阅读地图)

下一篇：[ITS翻译表_命令队列与完成](P16_ITS翻译表_命令队列与完成.md#16.1_三个查找层次怎样闭合一次翻译)
