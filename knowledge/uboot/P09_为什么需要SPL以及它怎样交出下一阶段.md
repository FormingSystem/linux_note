---
id: knowledge.system_software.uboot.loader_handoff
title: "为什么需要SPL以及它怎样交出下一阶段"
kind: concept
status: evolving
domains:
  - boot
  - memory
  - embedded
---

# 第9章\_为什么需要SPL以及它怎样交出下一阶段

[上一章的链接布局](P08_从链接布局到启动阶段的交接.md#8.1_镜像文件与运行时对象为什么不是同一份清单) 已经把文件字节与运行时占用分开：栈、GD、BSS 和缓冲区即使不全部出现在 `.bin` 中，也需要可靠的工作空间。现在带着这份空间账本回看第一阶段。如果完整 U-Boot 及其工作区超过当时可用的内存，而 DDR 还要由软件准备，应该怎样拆出一段能先运行的小程序？

前面的 i.MX6ULL 与 RK3566 路径已经说明，ROM 的能力、板级内存条件和前级固件会改变答案。本章把这些具体方案抽象为阶段分工，再沿一个 **SPL 建立所需内存条件、装入 U-Boot proper 并交出控制权** 的场景走完正常与失败路径。具体函数固定上游 v2022.10、提交 `4debc57a3da6c3f4d3f89a637e99206f4cea0a96`，入口见 [源码总索引](../../research/source_reading/uboot/navigation/README.md) 与 [加载交接导读](../../research/source_reading/uboot/navigation/P05_SPL装载与下一阶段交接导读.md)。

这里继续使用已经建立的区别：存储介质保存字节，装载把字节写入目标，入口决定从哪里取指，交接还须满足状态与参数合同。需要回看存储芯片、控制器与 CPU 取指关系时，可沿 [存储与执行路径](../foundations/computer_architecture/boot_storage_paths.md) 补足当前连接；本章不把“已经读到文件”当作“已经开始执行”。

## 9.1\_先有一小块可靠环境\_才能建立更大的环境

**讲解层次：概念层。** 处理器执行一条指令之前，取指地址必须已经能提供正确内容；C 函数还可能需要可靠的栈和工作数据。外部 DDR 的控制器、时钟、引脚、电气参数和必要训练尚未就绪时，不能仅因为地址图给它分配了范围，就把它当作可靠工作区。

沿用前面三类存储的职责：**Boot ROM** 是芯片启动固件的存放位置，CPU 从其中执行指令；**SRAM** 通常提供无需按外部 DDR 那样训练的片内工作空间，但可访问范围、保留区和电源条件仍由平台规定；**DDR/DRAM** 提供较大的主存，需要先满足控制器与器件的初始化条件。Boot ROM 不是另一颗替 CPU 执行初始化的处理器，流程图中的“ROM 做某事”通常是“CPU 正在执行 ROM 中的代码”。

这些内存名称还来自不同分类角度。**静态随机存取存储器（Static Random-Access Memory，SRAM）** 与 **动态随机存取存储器（Dynamic Random-Access Memory，DRAM）** 区分存储单元的保持方式；DRAM 需要刷新。**双倍数据率（Double Data Rate，DDR）** 描述相应接口在时钟两沿传输数据的方式，本专题谈到的 DDR 内存属于 DRAM。于是“初始化 DRAM”说的是使这类主存可用，“DDR 初始化”更具体地指控制器、接口和器件相关设置；它们不是先初始化两块不同内存，也不意味着每条 CPU 指令都因此快一倍。

再把存储介质放进来：SD/eMMC、NAND 和 SPI Flash 里的镜像字节不一定能直接作为 CPU 指令读取。ROM 可能只能从有限介质、固定格式和有限初始区域取数据；加载器需要把选定镜像复制到可执行位置。某些平台支持 **XIP（execute in place，原地执行）**，程序直接从可取指的映射存储执行，但其可写数据和栈仍须另有可靠位置。可取指地址与可写 RAM 不是同一个条件。

假设某平台的 ROM 能把一个小程序放进可用 SRAM。最小可行方案就是：小程序在 SRAM 中运行，用自己的栈和数据准备 DDR；确认 DDR 可用后，再把较大的程序装进去。建立 DDR 可用性的那段代码及其必要工作数据必须先放在 **已经可靠的环境**，不能把自己唯一依赖的存储前提留到执行之后才成立。这个环境常是 ROM 加片内 SRAM，也可能是平台明确支持的其他存储组合；“只能在 SRAM 执行”同样过于绝对。

图中的框是物理存储或控制器，箭头标明取指、配置、复制和后续使用，不是五个并行工作线程。图固定本节的教学场景，不声称所有 SoC 都采用这些地址关系。

```mermaid
flowchart LR
    media["非易失启动介质<br/>小加载器与完整镜像"] -->|ROM 路径读取小加载器| sram["当前可用 SRAM<br/>小程序、栈、GD、缓冲"]
    rom["片内 Boot ROM"] -->|最早提供指令| cpu["同一个启动 CPU"]
    sram -->|随后提供指令和工作数据| cpu
    cpu -->|写初始化配置并检查完成| ctl["DDR 控制器与 PHY"]
    ctl -->|建立可用访问条件| dram["外部 DDR<br/>后期程序与工作区"]
    media -->|DDR 可用后由加载路径搬入| dram
    dram -->|交接后提供指令和数据| cpu
```

这里的 PHY 是连接控制逻辑与外部存储信号的物理接口部分，是否有独立训练固件、哪些步骤由硬件完成，必须看具体控制器。本文只使用“初始化完成后该内存可可靠访问”的交接条件，不把某代 DDR 的训练步骤推广到全部产品。

## 9.2\_SPL与TPL是对约束的分工\_不是芯片等级

**SPL（Secondary Program Loader，二级程序加载器）** 是 U-Boot 工程中的一个精简加载阶段。它可以只保留早期硬件初始化、必要存储驱动和镜像加载能力，使这部分代码能在完整 U-Boot 尚不能进入的环境中运行。**U-Boot proper** 指后面的完整主程序，通常包含命令行及更完整的启动逻辑；它不是 SPL 的一个普通函数。

这一拆分保留了大程序的功能，又把最早环境需要承受的代码和数据缩小了。代价也很具体：多个镜像要分别构建和打包，阶段之间要约定地址、格式、入口与状态，还要维护版本匹配及内存占用；早期功能减少后诊断能力可能更有限。若 ROM 已能直接建立所需内存环境并装入完整程序，或者程序能在已有映射存储中运行，额外拆一层未必有价值。

仅看 `u-boot-spl.bin` 的文件大小仍然不够。假设一块教学板只给当前阶段留下 64 KiB 可用 SRAM，而代码/只读数据 40 KiB、已初始化数据 4 KiB、BSS 8 KiB、最坏栈 8 KiB、早期分配区 8 KiB、读取缓冲 4 KiB，合计就是 **72 KiB**。BSS 可以不占对应的镜像文件字节，却仍占运行内存。GD、对齐、ROM 保留空间和其他缓冲也必须进入实际预算；同一缓冲若确实分时复用，才可按已证明的生命周期减少同时占用。

若经过裁剪仍装不下，而平台允许更小程序先建立 DDR，再让较完整的 SPL 使用 DDR，就可能再引入 **TPL（Tertiary Program Loader，三级程序加载器）**。名字里的 tertiary 不表示它在时间上必须排在 SPL 后面；常见 U-Boot 顺序恰是 TPL 在 SPL 前。TPL 只保留打破当前内存约束所需的最小职责，再把加载能力交给 SPL。只有板级 ROM 协议、构建和装载路径支持这个交接，这种拆分才成立。

TPL 不能由名字被定义成“固定 16～32 KiB、永远负责 DDR 训练”的硬件模块。它是工程选择的软件阶段，大小与职责取决于本次约束。把这些候选画成分支，可以同时看见“直接进入 proper”和“先经过较小程序”的关系：

```mermaid
flowchart TD
    rom["芯片启动 ROM 或已有前级固件<br/>提供初始加载条件"] -.->|配置需要更早的小程序| tpl["可选 TPL<br/>准备下一交接所需条件"]
    rom -->|当前环境可容纳 SPL 时| spl["可选 SPL<br/>准备内存、加载后续组件"]
    tpl -->|加载并转入| spl
    rom -->|已有内存条件时可直接加载| proper["U-Boot proper<br/>完整启动策略与交互"]
    spl -->|装载镜像并按约定转入| proper
    proper -->|选择镜像、准备参数、移交执行| os["操作系统或其他载荷"]
```

图中的框是软件角色，箭头标出装载或控制转移，不是不同的 CPU 或固定物理地址。一次真实启动只采用配置选中的路径；虚线表示按需要增加更早阶段，不意味着其他实线分支都必须执行。下面再按同一维度比较它们需要的条件和增加的成本。

| 候选组织 | 前提与改变的环节 | 新成本或限制 |
| --- | --- | --- |
| ROM → proper | ROM 或前级已建立 proper 所需环境并支持其镜像 | 依赖该 ROM 的格式、配置能力和可用空间 |
| ROM → SPL → proper | 精简 SPL 及工作区能进入最早环境 | 多一份镜像和一条加载/交接协议 |
| ROM → TPL → SPL → proper | 更小 TPL 能先解决 SPL 的运行前提，平台支持下一阶段加载 | 更多阶段、镜像组合与调试边界 |
| 厂商 DDR 固件或 miniloader 参与 | 固件接口和打包工具明确规定其职责 | 必须另记二进制版本、参数和交接契约，不能只改称 TPL |

本版上游 [Generic SPL framework，U-Boot Phases](../../research/source_reading/uboot/upstream/v2022.10/doc/develop/spl.rst) 还描述可选 VPL 验证阶段，并明确其当时实现仍在演进。本章不把它加入固定主线。判断自己的板需要几层，要逐层回答“谁能把谁放到哪里、进入时什么已经可用”，不能从 SoC 型号、ARM32/ARM64 或 SRAM 总容量单独推出答案。

## 9.3\_从已学芯片路径判断SPL是否必要

前面 [i.MX6ULL 的 DCD 路径](P02_Armv7-A复位与i.MX6ULL的ROM装载.md#2.5_B2_ROM解释DCD_把板级DDR参数变成硬件配置) 已经给出一种完整方案：CPU 执行现有 ROM 代码，解释镜像中的板级配置数据，先建立 DDR 条件，再装入后续程序。这条路径不需要为相同职责凭空增加 SPL；IVT、Boot Data、DCD 字段和装载时序在该章就地说明。

但 SoC 名称也不能替工程选择答案。固定上游 v2022.10 的 `board/freescale/mx6ullevk/imximage.cfg` 提供非插件 DCD 分支，`configs/seeed_npi_imx6ull_defconfig` 则启用 SPL。它们说明同属 i.MX6ULL 仍要核对板配置与实际产物，不能仅凭一个模板未写某选项，就宣布全部相关分支不存在。

Rockchip 的前级也有不同来源与职责。回到 [RK3566 的实际配置与固件选择](P03_Armv8-A与RK3566的多阶段交接.md#3.4_先从板配置找到本次实际选择的固件) 区分已经核验的厂商链，再用本版 [Rockchip 文档](../../research/source_reading/uboot/upstream/v2022.10/doc/board/rockchip/rockchip.rst) 核对上游 TPL/SPL 和 miniloader 路线。厂商 DDR 固件不会因为功能相近就变成 U-Boot TPL；带有不同来源的旧配置则保留在 [历史身份记录](../../research/investigations/uboot_vendor_baselines.md#1.1_先拆开附件身份再比较启动方案)。当前问题始终是哪些前提已经由前级提供、哪些仍由本阶段建立。

## 9.4\_硬件需求应从下一次交接倒推

阶段职责已经选定，接下来要把它变成实际硬件需求。若下一镜像在 eMMC，执行加载的阶段就需要对应控制器、时钟、复位、引脚和驱动；若镜像已经由前级放进 RAM，就可能不需要再次初始化该存储。若 DRAM 尚不可用，使用它前必须完成平台要求的供电、时序和训练；具体由哪个阶段承担，取决于容量、已有固件与板级设计。

用于串口通信的 UART 常帮助观察启动，但“有日志更容易调试”不等于“所有 BootROM 都必须提供 UART 日志”。定时器（Timer）可能提供超时和初始化延时；I²C 是连接芯片与外部器件的控制总线，可能用来配置电源管理芯片（PMIC）；通用输入输出引脚（GPIO）可能控制外设复位。它们各自承担一段实际动作，是否需要由当前板与交接目标决定，不是一张固定的 SPL 必选外设清单。

| 当前交接需求 | 应确认的资源 | 需要保存的板级证据 |
| --- | --- | --- |
| 从指定介质读取下一镜像 | 存储/USB 等控制器及其时钟、引脚、协议 | SoC 启动模式表、板连接、构建配置与加载日志 |
| 开始使用 DRAM | 控制器、PHY、供电、板上颗粒与训练数据 | 芯片/板手册与对应初始化代码版本 |
| 早期分配栈和 GD | 当时已可访问且不会被覆盖的内存 | 初始 SP、保留区间与 map，不只看 SRAM 总容量 |
| 搬运镜像并转入 | 目标空间、当前执行区、栈、缓冲区及必要同步 | 源/目标范围、加载格式、入口约定和实际跳转路径 |
| 加载操作系统 | 所选载荷格式、参数/DTB、平台启动约定 | 具体启动命令与目标操作系统协议 |

这张表给出选择依赖的方法。真正写硬件时，还要落到选定 SoC 的控制器、寄存器、位域与访问效果，不能把 `SPI_FLASH_CMD`、`UART0_BASE` 一类示意名称当成跨芯片通用接口。前面的平台章节已经按具体控制器给出当前所需的字段与访问边界；本章继续追踪它们完成工作以后，加载框架怎样消费结果。

## 9.5\_SPL的完整周期是准备环境\_装载\_检查与交接

现在固定为“ROM 已把 SPL 放入可靠区域，由 SPL 建立所需 DDR 环境，再装入 proper”的主场景。**讲解层次：概念到实现映射，U-Boot v2022.10。** 同名 `board_init_f/r` 属于哪个镜像，已经在 [构建上下文](P05_从构建上下文找到实际进入镜像的函数.md#5.1_同名定义是否冲突_要问它们有没有进入同一次链接) 中分清；这里选 SPL 自己的初始化与公共加载框架，不套用主 U-Boot 的整套重定位序列。

本章用 L0～L5 描述加载器自身周期。在实际执行时间上，它发生在 proper 的 [S0～S5 周期](P07_先建立栈与GD再进入可用的C环境.md#7.2_从有限环境走到完整运行环境的S0至S5周期) 之前。SPL 也需要已经解释过的有限 C 环境，但两个程序各自建立自己的运行状态，不是共享一个持续运行的 `board_init_r()`。

| 本章阶段 | 进入条件与状态变化 | 与前文阶段的关系 |
| --- | --- | --- |
| L0 SPL 获得执行权 | 当前镜像、初始栈/GD 路径可执行 | 复用 [早期环境原理](P07_先建立栈与GD再进入可用的C环境.md#7.3_S0_先算预留边界_再移动栈_最后写入_GD)，具体宏属于 SPL 构建 |
| L1 建立加载所需硬件条件 | 板级早期路径准备时钟、DDR 或必要接口 | 不能从 proper 的 S1 初始化项列表推定本板 SPL 调用项 |
| L2 准备 SPL 公共服务 | BSS/栈交接及 `spl_init` 等按配置完成 | [GD 和分配器交接](P07_先建立栈与GD再进入可用的C环境.md#7.7_S1_到_S5_GD_搬了以后_谁接着使用它) 的 SPL 分支边界 |
| L3 选择来源并读取 | 候选设备、加载回调、RAM 中镜像内容逐步形成 | 仍是 SPL 的程序周期 |
| L4 完成当前配置要求的检查 | 描述中的大小、装载位置、入口及类型可用于交接 | 不是重新执行 proper 的链接器 |
| L5 交出控制权 | 按下一镜像 ABI 准备现场并跳转 | 成功进入 proper 才开始其 [S0～S5 周期](P07_先建立栈与GD再进入可用的C环境.md#7.2_从有限环境走到完整运行环境的S0至S5周期) |

L1 中，`dram_init()` 的名字不能独自证明 DDR 训练就发生在这次调用；它也可能接收前级已准备的环境并整理内存信息。必须继续追到板级定义和前级协议。某些 Rockchip 路径还支持返回 Boot ROM 继续加载，不能把箭头一律画成 SPL 自己直接读取所有阶段。

### 9.5.1\_SPL沿用哪些运行条件\_又省掉哪条主路径

先放大 L0～L2。SPL 的价值是把早期依赖与容量限制控制住，不是满足“没有设备模型、没有列表、没有重定位记录”的定义。v2022.10 的通用 `arch/arm/cpu/u-boot-spl.lds` 明确包含 `__u_boot_list`、`.binman_sym_table`、`.rel.dyn` 和 BSS，并用可配置断言检查镜像大小、BSS 大小及整体占用。板级也可能选用另一份脚本，因此看到通用脚本里的节不代表每个最终产物都非空。

这里的链接列表是构建时把同类描述符汇集成连续记录区，启动时按边界查找；它不是运行时指针链表。下面的加载器选择会用到这种登记，通用汇集协议在 [命令登记章节](P15_命令名怎样找到镜像里的实现函数.md#15.1.1_分散的登记怎样形成有边界的连续记录区) 继续展开。

运行路径要单独核对。同版 ARM32 `crt0.S` 在 `CONFIG_SPL_BUILD` 分支跳过主 U-Boot 的 `relocate_code()` 路径；这是一项具体实现事实，不能外推为所有架构、所有版本的 SPL 永远固定在一个地址。`CONFIG_SPL_STACK_R` 还可以支持后续移动栈与 GD，移动栈不等于复制整个代码镜像。

BSS 清零也有条件：通常在进入 `board_init_r()` 前完成；设置 `CONFIG_SPL_EARLY_BSS` 的路径可在 `board_init_f()` 前提前清零，前提是平台已有合适内存。没有通用 framework 的特殊路径更要检查自己的板级入口。不能只按函数名套一个不存在的通用 `spl_board_init_f()` 接口。

| 观察维度 | 本版通用 ARM32 主 U-Boot | 本版通用 ARM32 SPL |
| --- | --- | --- |
| 构建与脚本 | 主链接任务和主脚本 | 独立目标文件与脚本选择 |
| 链接列表 | 有收集规则 | 通用 SPL 脚本也有收集规则 |
| 主体复制与修正 | 通常经过 `relocate_code()` | 此 `crt0.S` 分支跳过该主路径 |
| BSS 建立 | `board_init_f()` 返回后的后续路径 | 通常在后续路径，可配置 early BSS |
| 栈与 GD | 从有限环境交接到目标环境 | 可按配置移动，不能等同代码重定位 |
| 硬件/加载能力 | 由板配置及各子系统决定 | 按空间与职责裁剪，不能固定写成“无网络、无环境” |

在继续装载之前，先做三个纸面判断。第一，SPL 的 map 里出现 `__u_boot_list` 是否矛盾？第二，主脚本里 BSS 与 `.rel.dyn` 起点相同，是否立即说明链接错误？第三，一块板不使用 SPL，是否就不能运行 U-Boot？

**解答：** 第一不矛盾，列表是组织描述符的机制，SPL 也可能需要。第二不能只看地址，要沿 S2～S4 核对源/目标位置和读写时间，确认后用者没有破坏前用者仍需的状态。第三可以由其他前级提供内存和加载条件，阶段是否存在取决于系统约束。三个判断共同说明：先看当前程序的职责和生命周期，再看它的节名与函数名。现在回到 L3，继续追踪谁提供下一份镜像以及加载结果保存在哪里。

### 9.5.2\_候选设备与镜像描述怎样连接加载回调

L3 的公共入口在 `common/spl/spl.c` 的 `board_init_r()`。它创建候选设备数组 `spl_boot_list` 和本次镜像描述 `spl_image`；这些是当前调用的对象。板级 `board_boot_order()` 填候选顺序，公共代码按顺序查找已链接进当前镜像的加载器，再由回调完成该介质与格式的处理。描述中的 `load_addr` 是装载目的地址，`entry_point` 是后续执行入口，二者不能默认相等。

| 对象 | 状态保存位置与写入者 | 后续读取者 |
| --- | --- | --- |
| 候选设备列表 | SPL `board_init_r` 的数组，板级钩子填充 | `boot_from_devices` 顺序尝试 |
| 加载器记录 | 当前 SPL 的链接列表，构建时登记设备类型和回调 | `spl_ll_find_loader` 按设备类型匹配 |
| `struct spl_image_info` | 当前调用栈上的镜像描述，加载回调及解析路径填写 | 检查、修正和下一镜像分派路径 |
| 目标镜像字节 | 已准备好的目标 RAM，由存储读取路径写入 | 检查代码，随后才是目标 CPU 执行流 |

上述类型、字段及回调的唯一实现见 [加载对象与选择实现](../../research/source_reading/uboot/source_explanations/P05_SPL装载与下一阶段交接实现.md#5.1_L2到L3_候选设备与加载器记录怎样相遇)。SPL 的 `spl_init()` 失败会导致停止；`GD_FLG_SPL_INIT` 用来记录公共初始化进度，不是多 CPU 之间的抢占标志或锁。

## 9.6\_加载失败之后\_什么能回退\_什么已经改变

读取到一些字节、解析出入口、允许跳转，是三种不同状态。如果头部检查或当前要求的完整性检查失败，不能继续消费一个“看起来像地址”的字段。当前公共框架可以转试下一个候选设备；所有候选失败则停止，不把未成功的描述交给下一阶段。

但 **失败不等于回滚**：加载器可能已向目标 RAM 写入部分内容，也可能改变控制器状态。后续尝试必须重新建立自己所需的描述和内容；公共框架复用镜像描述对象，并不替每个加载器事务式恢复所有内存。具体清理、覆盖和失败副作用属于加载器契约。[加载结果与退出实现](../../research/source_reading/uboot/source_explanations/P05_SPL装载与下一阶段交接实现.md#5.2_L3到L5_成功结果怎样成为交接入口) 保留实际顺序。

```mermaid
sequenceDiagram
    autonumber
    participant F as SPL公共框架
    participant L as 装载包装与设备回调
    participant R as 目标RAM与镜像描述
    participant N as 下一阶段
    F->>L: L3 请求装载当前候选
    L->>R: 读取镜像并填写装载信息
    L->>R: L4 装载成功后执行当前启用的检查
    L-->>F: 返回最终结果
    alt 装载或检查失败
        F->>F: 转试下一候选；全部失败则停止
        Note over F,R: 已写RAM不保证恢复，禁止据失败描述跳转
    else 当前要求全部满足
        F->>N: L5 按目标类型和ABI交接
    end
```

第 2 步允许发生部分写入；第 3 步只在装载成功后执行当前启用的检查，并非无条件解析失败数据。第 5 步不能画成“擦掉刚才所有操作”；第 6 步前仍须完成所选路径的修正和交接准备，也不代表每种目标都使用同一条函数调用。

例如，直接进入 U-Boot 的弱默认路径使用 `entry_point` 构成无参数入口函数并调用；加载 Linux 或可信固件时还可能需要设备树、参数、异常级与缓存状态等不同协议。SPL 也可能按配置直接启动操作系统，因此“下一阶段必然是 proper”只是本章主场景。所选格式允许裸镜像时，框架行为又不同于有头部格式；CRC 校验也不能代替密码学认证。这里的“成功”只能按实际启用的检查解释。

## 9.7\_用一个可运行模型观察回退与禁止交接

下面的宿主 C 模型使用两个内存数组模拟主、备来源，用另一数组模拟目标 RAM。教学格式的前四字节必须是 `DEMO`，第五字节给出入口偏移；这不是 U-Boot 镜像格式，也不执行数组里的机器码。它保留的关键过程是 **先检查可用环境、允许装载写入、检查结果、失败回退、成功才发布交接信息**。

完整材料为 [loader_handoff.c](../../labs/system_software/uboot/loader_handoff/loader_handoff.c)。与上游的差异是模型只在成功后写结果对象，真实加载器可能在失败前已部分填写同一个描述；不要据模型推断上游具有事务提交机制。

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct image_result {
    size_t size;
    size_t entry_offset;
    const char *source;
};

struct candidate {
    const char *name;
    const unsigned char *bytes;
    size_t size;
};

static bool try_load(const struct candidate *candidate,
                     unsigned char *ram, size_t capacity,
                     struct image_result *result)
{
    printf("try %s\n", candidate->name);
    if (candidate->size < 8 || candidate->size > capacity) {
        puts("range rejected before copy");
        return false;
    }
    memcpy(ram, candidate->bytes, candidate->size);
    /* 失败检查发生在复制之后，RAM 已可能改变，不能把失败当成回滚。 */
    if (memcmp(ram, "DEMO", 4) != 0) {
        puts("header rejected after copy");
        return false;
    }
    const size_t entry = ram[4]; /* 教学格式：第五字节是数组内入口偏移。 */
    if (entry < 8 || entry >= candidate->size) {
        puts("entry rejected after copy");
        return false;
    }
    *result = (struct image_result){candidate->size, entry, candidate->name};
    return true;
}

int main(int argc, char **argv)
{
    bool ram_ready = true, fail_all = false;
    if (argc == 2 && strcmp(argv[1], "no-ram") == 0)
        ram_ready = false;
    else if (argc == 2 && strcmp(argv[1], "fail") == 0)
        fail_all = true;
    else if (argc != 1)
        return 2;

    unsigned char ram[64] = {0};
    const unsigned char good[16] = {'D', 'E', 'M', 'O', 8};
    const unsigned char bad[16] = {'B', 'A', 'D', '!', 8};
    struct candidate devices[] = {
        {"primary", bad, sizeof(bad)},
        {"backup", fail_all ? bad : good, sizeof(good)}
    };
    struct image_result result = {0};
    if (!ram_ready) {
        puts("RAM unavailable: no copy, no handoff");
        return 3;
    }
    for (size_t i = 0; i < sizeof(devices) / sizeof(devices[0]); ++i) {
        if (try_load(&devices[i], ram, sizeof(ram), &result)) {
            printf("handoff model: source=%s size=%zu entry=%zu\n",
                   result.source, result.size, result.entry_offset);
            return 0; /* 只报告交接条件，不把数组当机器码执行。 */
        }
    }
    printf("all failed: RAM starts with %c, no handoff\n", ram[0]);
    return 4;
}
```

在 Linux Bash 或 MSYS2 Bash、宿主 GCC 环境执行，输出写入独立临时目录：

```bash
# linux-note 仓库根目录。
loader_lab=$(mktemp -d "${TMPDIR:-/tmp}/uboot-loader.XXXXXX")
gcc -std=c11 -Wall -Wextra -Werror \
  labs/system_software/uboot/loader_handoff/loader_handoff.c \
  -o "$loader_lab/loader_handoff.exe"
"$loader_lab/loader_handoff.exe"
```

默认先从主来源读入错误头部，再从备来源得到有效内容：

```text
try primary
header rejected after copy
try backup
handoff model: source=backup size=16 entry=8
```

给程序加参数 `fail`，两个候选都失败，最后输出 `all failed: RAM starts with B, no handoff`，返回 4。RAM 里的 `B` 说明失败装载已经改变目标，但这并未获得执行许可。加参数 `no-ram` 则在尝试任何来源以前返回 3，输出 `RAM unavailable: no copy, no handoff`。真实故障中应同样区分“还不能写目标内存”和“可以写，但镜像或读取失败”，否则很容易在错误层反复换文件。

再做两个修改预测。把有效镜像的入口字节从 8 改成 16，会怎样？**答案：** 入口等于长度，已经落在半开区间之外，因此备来源也失败，不交接。把主来源改成有效镜像呢？**答案：** 主来源成功后立即结束候选循环，不再访问备来源；回退列表不是每次把所有来源都执行一遍。

现在可以从容量、已有前级能力和下一次交接需要，判断是否拆出 SPL，也能沿 L0～L5 区分“运行环境成立、内容已读入、检查已通过、允许交出入口”。还剩一个容易混在一起的问题：SPL 把 proper 放进 DDR，是否就意味着改变了物理地址映射？proper 随后搬迁自己，又怎样处理旧地址引用？[下一章](P10_镜像搬迁为什么不等于改变内存映射.md) 固定同一套参与者，分别追踪复制字节、修改引用和改变地址解释的作用。

---

上一篇：[从链接布局到启动阶段的交接](P08_从链接布局到启动阶段的交接.md)

专题导航：[阅读地图](大纲.md#1.1_从可执行条件走到完整命令周期)

下一篇：[镜像搬迁为什么不等于改变内存映射](P10_镜像搬迁为什么不等于改变内存映射.md)
