---
id: research.boot_parameters.source_explanations.linux_receive
title: "Linux启动参数接收与分派实现"
kind: source
status: evolving
domains:
  - boot
  - linux
  - source_reading
---

# 第1章\_Linux启动参数接收与分派实现

当引导程序跳入 Linux 时，它交出的是入口协议规定的寄存器值与 RAM 对象。Linux 必须先保存地址，再把其中的命令行复制到自身状态中，最后逐项分派。本页沿这段接收过程解释具体实现；环境表怎样形成最终 DTB 属于发送侧，不在这里重新展开。

本页固定 NXP `linux-imx` Linux 6.12.20、提交 `dfaf2136deb2af2e60b994421281ba42f1c087e0`。裁剪片段保留源文件原有许可证，**中文 Doxygen 与行内注释均为仓库补充，非上游原文**；省略位置明确标出，片段不是可直接替换上游函数的实现。

| 关联阅读 | 入口 |
| --- | --- |
| 本模块的参与者、阶段和观察任务 | [Linux 接收与分派导读](../navigation/P01_Linux启动参数接收与分派导读.md#1.1_先把传输对象和消费者分开) |
| 来源、配置快照和所有模块入口 | [总索引](../navigation/README.md#1.2_版本身份与证据边界)、[Linux 源码基线](../../linux/SOURCE_BASELINE.md#1.1_当前来源) |
| 连续教材中的交接场景 | [U-Boot 环境变量怎样成为 Linux 启动参数](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md) |
| 发送侧镜像与最终入口现场 | [U-Boot 镜像解析与 Linux 交接导读](../../uboot/navigation/P11_镜像解析与Linux交接导读.md) |

本页每组实现只在下列标题展开，模块导读与知识正文据此链接，避免同一版本的函数体重复维护。

| 实现簇 | 唯一讲解标题 |
| --- | --- |
| `preserve_boot_args`、`__primary_switched`、ARM64 `setup_arch/setup_machine_fdt` | [ARM64 地址接收](#1.2_ARM64怎样保留并验证DTB地址) |
| `early_init_dt_verify/scan/scan_nodes/scan_chosen` 与 CMDLINE 分支 | [OF 属性复制与策略](#1.3_OF怎样复制bootargs并应用配置)；地址验证上下文见 [1.2 节](#1.2_ARM64怎样保留并验证DTB地址) |
| ARM32 `setup_arch/setup_machine_fdt/setup_machine_tags`、`parse_tag_cmdline` | [DT 与 ATAGS 选择](#1.4_ARM32怎样选择DT或ATAGS) |
| `setup_command_line` 与三个命令行缓冲区 | [副本建立](#1.5_setup_command_line为什么保留两个副本) |
| `parse_early_param/do_early_param`、`parse_one`、`do_initcall_level` | [分时消费](#1.6_early参数与参数表怎样分时消费) |
| `unknown_bootoption/obsolete_checksetup/repair_env_string`、`parse_args` 的分隔符、`set_init_arg/run_init_process` | [init 输入形成](#1.7_未知参数和双横线怎样改变init输入) |
| `cmdline_proc_show/proc_cmdline_init` | [保存文本的展示](#1.8_proc_cmdline展示保存文本而非消费结果) |

## 1.1\_状态载体与端到端时序

本页的 S0～S5 是接收侧局部编号，与 [固件镜像交接的 M0～M5](../../../../knowledge/uboot/P18_内存镜像如何变成Linux入口现场.md#18.2_同一份镜像为何需要源地址加载地址和入口地址) 按下表衔接，不能与 U-Boot 早期运行环境的同名阶段混用。

| 本页阶段 | 对应公共周期 | 交接边界 |
| --- | --- | --- |
| S0 取得入口参数 | [M5 交出执行](../../../../knowledge/uboot/P18_内存镜像如何变成Linux入口现场.md#18.2_同一份镜像为何需要源地址加载地址和入口地址) | 消费 M3 已准备好的 DTB 地址 |
| S1～S2 验证与取入 | [M5 之后的内核接收](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md#19.3_处理器传地址以后Linux怎样把参数取进来) | 进入 Linux 的地址访问、属性扫描与命令行选择 |
| S3～S5 建立副本、分派及展示 | [接收后的消费](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md#19.4_同一行文本怎样分别变成内核设置和init输入) | 内核自行保存与解析，已经不再读取 U-Boot 环境表 |

这些状态不是共享一个生命周期的“参数对象”。DTB 地址先由入口汇编保存，内核命令行先复制到静态数组，再复制到长期保留与可修改的缓冲区。图中箭头表示具体的保存、复制或消费，不表示两个名称是同一个对象。

```mermaid
flowchart TD
    dtb["RAM 中最终 DTB：/chosen/bootargs"] -->|"S0：x0 携带物理地址"| reg["ARM64 x21 → __fdt_pointer"]
    reg -->|"S1：映射与验证"| fdt["initial_boot_params：DTB 虚拟地址"]
    fdt -->|"S2：有界复制属性并应用配置"| boot["boot_command_line 静态数组"]
    boot -->|"复制，供 early 解析"| tmp["tmp_cmdline 临时数组"]
    boot -->|"S3：保存文本"| saved["saved_command_line 长期缓冲区"]
    boot -->|"S3：建立可修改副本"| parse["static_command_line 解析缓冲区"]
    parse -->|"S4：匹配注册表并调用"| kernel["参数处理器持有的内核状态"]
    parse -->|"S4：未消费项与分隔符规则"| init["argv_init 与 envp_init 指针数组"]
    init -->|"S5：kernel_execve 复制到新程序"| user["首个用户程序 argv 与 environ"]
    saved -->|"S5：seq_puts 只读输出"| proc["/proc/cmdline"]
```

这是 AArch64、设备树、没有额外 bootconfig 输入时的主线。ARM32 的入口替换为 r2 与 `__atags_pointer`，DT 路径仍汇入 `initial_boot_params`；ATAGS 分支则直接生成 `boot_command_line`。[1.4 节](#1.4_ARM32怎样选择DT或ATAGS)给出准确差量。bootconfig 可以增加副本内容，[1.5 节](#1.5_setup_command_line为什么保留两个副本)说明其边界。

```mermaid
sequenceDiagram
    participant entry as 入口汇编
    participant arch as setup_arch
    participant of as OF 早期扫描
    participant main as start_kernel
    participant parser as 参数解析器
    participant init as 用户态 init
    entry->>entry: S0 保存 x0 到 x21，再写 __fdt_pointer
    entry->>main: 进入 start_kernel
    main->>arch: setup_arch 接收命令行指针出口
    arch->>of: S1 映射并验证 DTB
    of->>of: S2 扫 chosen，写 boot_command_line
    of-->>arch: 交接对象已接收
    arch->>parser: parse_early_param 使用临时副本
    parser-->>arch: early 回调已处理，done 置位
    arch-->>main: 返回 command_line
    main->>main: S3 setup_command_line 建立两个副本
    main->>parser: S4 parse_args 消费 static_command_line
    alt 匹配注册参数
        parser->>parser: 回调写对应内核状态
    else 未消费项或双横线之后
        parser->>parser: 按规则填 argv_init 或 envp_init
    end
    main->>init: S5 后续启动阶段 kernel_execve
```

S0～S4 是启动 CPU 上的顺序初始化，不是 U-Boot 与 Linux 通过 IPI、消息队列或持续回调交换变量。跨阶段的通信载体就是 RAM 对象、内核数组和指针。功能检查包括 DTB 头验证、字符串长度边界与参数回调返回值；日志只暴露检查结果，不额外保证所有参数被正确消费。

## 1.2\_ARM64怎样保留并验证DTB地址

源码位置：[arch/arm64/kernel/head.S](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm64/kernel/head.S#L169)、[arch/arm64/kernel/setup.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm64/kernel/setup.c#L169)。协议原件见 [ARM64 booting.rst](../../linux/Documentation/arch/arm64/booting.rst) 的 `Setup the device tree` 与 `Call the kernel image`：主 CPU 入口 x0 为 DTB 物理地址，x1～x3 为零。

`primary_entry` 先调用 `preserve_boot_args`。下列两段不相邻，第二段位于完成早期映射后的 `__primary_switched`；中间的异常级处理、页表建立和栈设置未展开。

```asm
/**
 * @brief 仓库补充：保存入口寄存器，避免初始化过程丢失 DTB 地址。
 * @note 裁剪 preserve_boot_args，省略其缓存维护分支；x21 跨早期调用保留。
 */
mov     x21, x0
adr_l   x0, boot_args
stp     x21, x1, [x0]       // 保存入口 x0、x1 的值
stp     x2, x3, [x0, #16]   // 保存入口 x2、x3 的值

/* 下列来自 __primary_switched；不是紧接上面语句执行。 */
str_l   x21, __fdt_pointer, x5   // 把 DTB 物理地址存入 C 代码可读的全局状态
/* 省略 kimage_voffset、启动模式和其他早期初始化。 */
bl      start_kernel
```

`__fdt_pointer` 是 `phys_addr_t` 类型、带 `__initdata` 的启动状态，不是 `char *bootargs`。`start_kernel` 随后调用架构 `setup_arch`，后者令 `*cmdline_p = boot_command_line`，再调用 `setup_machine_fdt(__fdt_pointer)`。

```c
/**
 * @brief 仓库补充：把 DTB 物理地址变成可扫描的内核地址。
 * @param dt_phys 引导协议交入的 DTB 物理地址。
 * @note 裁剪 setup_machine_fdt；省略错误日志全文、机型名称等后续处理。
 */
int size;
void *dt_virt = fixmap_remap_fdt(dt_phys, &size, PAGE_KERNEL);

if (dt_virt)
    memblock_reserve(dt_phys, size); /* 保留 DTB 所占内存范围 */

if (!early_init_dt_scan(dt_virt, dt_phys)) {
    /* 上游先打印无效 DTB 的诊断，再停止启动推进。 */
    while (true)
        cpu_relax();
}
```

**实现原理。** `fixmap_remap_fdt` 提供虚拟映射；这里不能对该 fixmap 地址随意用 `__pa` 反推原物理地址，所以两个地址一起交给 OF。`early_init_dt_verify` 检查指针及 FDT 头，成功后把 `dt_virt` 写入 `initial_boot_params`，把物理地址写入 `initial_boot_params_pa`，再计算 CRC 并扫描根节点。成功只表示可以开始解释该 DTB，不表示设备驱动已初始化。

**可修改性说明。** 入口寄存器、保存位置、映射和保留范围必须成套维护。只改变 x21 的用途，却遗漏 `__primary_switched`，会把错误地址递交给 C 代码；绕过验证可能让后续扫描访问无效内存。应分别核对协议、地址映射和 DTB 内容，不能用后期 `/proc/cmdline` 检查替代启动前的地址保证。以上功能不依赖某个调试开关才成立，错误日志缺失也不使非法 DTB 变得可用。

## 1.3\_OF怎样复制bootargs并应用配置

源码位置：[drivers/of/fdt.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/drivers/of/fdt.c#L1017)。`early_init_dt_scan` 在验证通过后调用 `early_init_dt_scan_nodes`，后者以 `boot_command_line` 作为目的数组调用 `early_init_dt_scan_chosen`。扫描仍针对扁平设备树，不要求先把所有节点展开成运行期对象。

```c
/**
 * @brief 仓库补充：从 chosen 取得命令行，再按配置选择最终字符串。
 * @param cmdline 调用者提供的 COMMAND_LINE_SIZE 字节目的数组。
 * @note 裁剪 early_init_dt_scan_chosen；省略 initrd、elfcorehdr、rng-seed 处理。
 */
node = fdt_path_offset(fdt, "/chosen");
if (node < 0)
    node = fdt_path_offset(fdt, "/chosen@0");
if (node < 0)
    goto handle_cmdline; /* 没有 chosen 也必须处理编译时命令行策略 */

/* 此处省略 chosen 中其他属性的处理。 */
p = of_get_flat_dt_prop(node, "bootargs", &l);
if (p != NULL && l > 0)
    strscpy(cmdline, p, min(l, COMMAND_LINE_SIZE));

handle_cmdline:
#ifdef CONFIG_CMDLINE
#if defined(CONFIG_CMDLINE_EXTEND)
    strlcat(cmdline, " ", COMMAND_LINE_SIZE);
    strlcat(cmdline, CONFIG_CMDLINE, COMMAND_LINE_SIZE);
#elif defined(CONFIG_CMDLINE_FORCE)
    strscpy(cmdline, CONFIG_CMDLINE, COMMAND_LINE_SIZE);
#else
    if (!((char *)cmdline)[0])
        strscpy(cmdline, CONFIG_CMDLINE, COMMAND_LINE_SIZE);
#endif
#endif
```

**实现原理。** `fdt` 指向 `initial_boot_params`，属性读取返回 DTB 内的地址；`strscpy` 才把字节复制进 Linux 数组。长度受属性长度与 `COMMAND_LINE_SIZE` 共同约束，过长输入不会因此得到完整保留。启动后再改某份 U-Boot 环境文件，不会反向更新这个已经复制的数组。

| 本版本配置与路径 | S2 形成的内容 |
| --- | --- |
| 默认 OF 策略，DT bootargs 非空 | 保留 DT 字符串 |
| 默认 OF 策略，DT 字符串为空或没有提供 | 使用 `CONFIG_CMDLINE` |
| `CMDLINE_FORCE` | 用 `CONFIG_CMDLINE` 替换前面得到的字符串 |
| 公共 OF 代码的 `CMDLINE_EXTEND` 分支 | DT 字符串在前，空格及 `CONFIG_CMDLINE` 在后 |

这张表描述代码分支，还需要查目标架构能否选到它。[arch/arm64/Kconfig](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm64/Kconfig#L2352) 在本版本仅提供 `CMDLINE_FROM_BOOTLOADER` 与 `CMDLINE_FORCE`，没有 ARM64 的 EXTEND 选择。不能因为公共 OF 文件出现该宏，就在 ARM64 配置步骤中要求启用一个不存在的选项。

**可修改性说明。** 修改拼接顺序会改变重复参数出现的先后，也可能使部分文字越过长度上限；是否后值覆盖前值由具体参数回调决定。不能把“拼接成功”当成“每个值都有效”。本次仅解释启动命令行，不能删除同函数的 initrd、随机种子等处理：它们是另一类交接对象，具有独立副作用。

## 1.4\_ARM32怎样选择DT或ATAGS

源码位置：[head-common.S](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm/kernel/head-common.S)、[setup.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm/kernel/setup.c#L1102)、[devtree.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm/kernel/devtree.c#L192)、[atags_parse.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm/kernel/atags_parse.c#L121)。协议见 [ARM booting.rst](../../linux/Documentation/arch/arm/booting.rst) 的 `Setup the kernel tagged list`、`Setup the device tree` 与 `Calling the kernel image`。

ARM32 入口的 r2 可能携带 DTB 或 ATAGS 物理地址，r1 另携带机器类型号。`__mmap_switched` 先将 r2 暂存 r8，完成内存初始化后保存到 `__atags_pointer`；这个历史字段名不意味着其中只能放标签地址。

```c
/**
 * @brief 仓库补充：先尝试 DT 机器识别，再按架构配置尝试标签路径。
 * @note 裁剪 ARM32 setup_arch，省略处理器准备、报错和其余架构初始化。
 */
if (__atags_pointer)
    atags_vaddr = FDT_VIRT_BASE(__atags_pointer);

/* 此处省略 setup_processor。 */
if (atags_vaddr) {
    mdesc = setup_machine_fdt(atags_vaddr);
    if (mdesc)
        memblock_reserve(__atags_pointer, fdt_totalsize(atags_vaddr));
}
if (!mdesc)
    mdesc = setup_machine_tags(atags_vaddr, __machine_arch_type);
/* 若仍无 mdesc，上游进入无效 DTB 或机器号的错误处理。 */
```

DT 成功分支的 `setup_machine_fdt` 调用 `early_init_dt_verify`，匹配机器描述、处理配置允许的板级 DT fixup，再调用 `early_init_dt_scan_nodes`，因而回到 [1.3 节](#1.3_OF怎样复制bootargs并应用配置)的公共 chosen 处理。

ATAGS 是按标签类型排列的传统启动信息列表。`default_command_line` 初值为 `CONFIG_CMDLINE`；扫描遇到 `ATAG_CMDLINE` 时，通过标签表调用下列处理器。

```c
/**
 * @brief 仓库补充：把 ATAG_CMDLINE 合并到 ARM32 的默认字符串。
 * @param tag 当前命令行标签；完整列表扫描与机器 fixup 在调用层。
 * @note 裁剪 parse_tag_cmdline，保留全部命令行配置分支。
 */
#if defined(CONFIG_CMDLINE_EXTEND)
    strlcat(default_command_line, " ", COMMAND_LINE_SIZE);
    strlcat(default_command_line, tag->u.cmdline.cmdline,
            COMMAND_LINE_SIZE);
#elif defined(CONFIG_CMDLINE_FORCE)
    pr_warn("Ignoring tag cmdline (using the default kernel command line)\n");
#else
    strscpy(default_command_line, tag->u.cmdline.cmdline,
            COMMAND_LINE_SIZE);
#endif
```

**实现原理。** `setup_machine_tags` 的局部指针 `from` 初始指向 `default_command_line`，机器 `fixup` 有机会修改它；标签解析完后由该函数复制 `from` 到 `boot_command_line`。随后 ARM32 `setup_arch` 再复制到自己的 `cmd_line` 数组，令 `*cmdline_p = cmd_line`，保留原始接收数组供 early 解析等用途。

[ARM Kconfig](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/arch/arm/Kconfig#L1508)确实提供 EXTEND；但此 ATAGS 分支得到的是 **CONFIG_CMDLINE 在前、标签字符串在后**，与公共 OF 分支相反。默认 ATAGS 分支在遇到命令行标签时直接复制标签内容；不能把 OF“只有空串才回退”的条件原样套进这段代码。

**可修改性说明。** 修改输入识别会影响机器选择、内存保留和后续命令行，不是只改一个字符串入口。必须同时核对目标配置是否支持 ATAGS、DT 与板级 fixup，不把分支回退理解成任意平台都有的运行期保障。本次没有执行 ARM32/ARM64 镜像构建或目标启动，源码分支存在不证明实板走过它。

## 1.5\_setup\_command\_line为什么保留两个副本

源码原件：[init/main.c](../../linux/init/main.c)，函数 `setup_command_line`。如果解析器把空格或等号改成 NUL 以取得名称和值，原字符串便不能再原样显示。因此内核把“供查询的文本”与“允许切词的存储”分开。

```c
/**
 * @brief 仓库补充：分开保留文本与可被解析器原地修改的文本。
 * @param command_line setup_arch 提供的解析输入。
 * @note 裁剪 setup_command_line；省略 xlen/ilen 计算、分配失败 panic 和额外 init 参数拼接。
 */
len = xlen + strlen(boot_command_line) + ilen + 1;
saved_command_line = memblock_alloc(len, SMP_CACHE_BYTES);
/* 上游在此检查 saved_command_line 分配失败。 */
len = xlen + strlen(command_line) + 1;
static_command_line = memblock_alloc(len, SMP_CACHE_BYTES);
/* 上游同样检查分配失败。 */

if (xlen) {
    strcpy(saved_command_line, extra_command_line);
    strcpy(static_command_line, extra_command_line);
}
strcpy(saved_command_line + xlen, boot_command_line);
strcpy(static_command_line + xlen, command_line);
```

**实现原理。** `saved_command_line` 从 `boot_command_line` 建立，`static_command_line` 从架构返回的 `command_line` 建立；ARM64 主线两者最初指向同一输入，ARM32 已先做一份架构副本。`boot_command_line` 带 `__initdata`，不能作为启动结束后仍需读取的唯一存储；保留副本的指针带 `__ro_after_init`，其内容供后续查询和 initcall 参数重新解析使用。

当 bootconfig 配置和输入生效时，`setup_boot_config` 可准备 `extra_command_line`、`extra_init_args`。本函数将额外内核选项置于普通命令行之前，避免普通命令行中的 `--` 提前截断它们；保存副本还会记录额外 init 参数及对应分隔。因此保存文本不保证与 DT 属性逐字相等。bootconfig 的输入格式与完整解析不属于本页，只保留它对本函数长度、顺序和观察结果的影响。

**可修改性说明。** 不应为了少复制一次而让两个指针共用可修改缓冲区，否则原地切词会破坏日志与 `/proc/cmdline`。若增加输入来源，长度计算、拼接顺序、init 分隔符与两类副本必须同步审查；省略的分配失败 `panic` 不能在真实修改中移除。

## 1.6\_early参数与参数表怎样分时消费

源码原件：[init/main.c](../../linux/init/main.c) 的 `parse_early_param`、`do_early_param`、`start_kernel`、`do_initcall_level`，以及 [kernel/params.c](../../linux/kernel/params.c) 的 `parse_one` 与 `parse_args`。

```c
/**
 * @brief 仓库补充：early 解析使用临时副本，并在本次启动中只执行一次。
 * @note 以下为 parse_early_param 的关键部分。
 */
static int done __initdata;
static char tmp_cmdline[COMMAND_LINE_SIZE] __initdata;

if (done)
    return;
strscpy(tmp_cmdline, boot_command_line, COMMAND_LINE_SIZE);
parse_early_options(tmp_cmdline);
done = 1;
```

`parse_early_options` 经 `parse_args` 将各项交给 `do_early_param`。它遍历 `__setup_start` 到 `__setup_end` 的登记记录，匹配 `early` 标记和名称；还为 `console` 到 `earlycon` 提供专门匹配条件。回调返回非零时打印 malformed 告警。early 阶段不把其余未匹配项直接送给 init，而是允许后续阶段再解释。

ARM64、ARM32 的 `setup_arch` 都调用 early 解析；公共 `start_kernel` 稍后再次调用时，`done` 避免重复副作用。因此图中 S3 前出现 early 消费不是绘图错误：某些参数就是为了在完整通用初始化前建立条件。

```c
/**
 * @brief 仓库补充：普通启动解析先查 __param 表，再调用未匹配处理器。
 * @note 裁剪 start_kernel，省略本语句前后的其他初始化。
 */
after_dashes = parse_args("Booting kernel",
                         static_command_line, __start___param,
                         __stop___param - __start___param,
                         -1, -1, NULL, &unknown_bootoption);
```

`parse_one` 对名称匹配的 `kernel_param` 检查 level 是否处于本次范围，检查缺值是否合法，再经 `kernel_param_lock`、`param_check_unsafe`、`ops->set` 和解锁完成设置。`param_check_unsafe` 可在安全锁定条件下拒绝硬件参数，也可为标为 unsafe 的设置记录 taint；不能把它仅当作打印提示。参数表里的 `mod` 表示参数所属模块上下文，`ops` 是转换与设置操作，`level` 控制消费阶段；它们不是 U-Boot 的环境记录。普通启动调用范围为 `-1..-1`，匹配但不在该 level 的项暂不设置，也不转交未知处理器。后续 `do_initcall_level` 在每一层初始化前，用保留命令行的复制品再次解析该层参数。

**实现原理。** 名称登记与实际消费时机共同决定效果。内建模块的参数可以登记在内核参数表中；尚未加载的模块并没有因此自动出现并执行。`parse_args` 记录参数转换错误并返回错误指针，参数存在于保存文本不表示设置成功。[Linux v6.12 官方参数说明](https://www.kernel.org/doc/html/v6.12/admin-guide/kernel-parameters.html)开头的模块参数说明可用于核对用户态加载工具如何再利用 `/proc/cmdline`。

**可修改性说明。** 不得让 early 回调依赖此时尚未建立的运行期服务，也不能移除 `done` 后默认回调可重复执行。新增普通参数须同时选择注册方式、level 和设置操作；修改 level 可能改变“哪个初始化之前已经可见”的保证。诊断输出与 unsafe 检查必须和真正的 `ops->set` 区分，未出现告警不是已执行所有消费者的证明。

## 1.7\_未知参数和双横线怎样改变init输入

源码原件：[init/main.c](../../linux/init/main.c) 的 `unknown_bootoption`、`obsolete_checksetup`、`repair_env_string`、`set_init_arg`、`run_init_process`；[kernel/params.c](../../linux/kernel/params.c) 的 `parse_args`。

`unknown_bootoption` 不是“无条件把未识别内容丢给用户态”。它先处理已有体系：sysctl 参数别名、旧式 `__setup` 回调及 early 已处理的名字；只有没有被这些路径消费的项，才继续判断模块形式与 init 输入。

```c
/**
 * @brief 仓库补充：未知普通参数先排除已有消费者与模块形式。
 * @note 裁剪 unknown_bootoption，后面的数组容量检查与写入在文字中说明。
 */
size_t len = strlen(param); /* 在恢复等号之前记录参数名长度 */

if (sysctl_is_alias(param))
    return 0;
repair_env_string(param, val);
if (obsolete_checksetup(param))
    return 0;
if (strnchr(param, len, '.'))
    return 0; /* 名字含点：不把未消费模块形式误传给 init */
```

`repair_env_string` 将切词时被分开的名称和值重新连成 `name=value`，并处理引号导致的偏移。`obsolete_checksetup` 按登记表调用 `__setup` 处理器，并识别已处理 early 名称；旧式不等于“都已废弃”，常见 `init=`、`rdinit=` 仍通过这套登记参与启动。

后半段在 `val` 非空时把文字加入 `envp_init`，同名环境项可以替换；无值时加入 `argv_init`。数组有容量限制，越界风险通过 `panic_later` 与 `panic_param` 记录并在后续合适时机报错，不是无限制接收。`init=` 和 `rdinit=` 处理器还会清除先前累计的额外 argv 项，避免旧引导器预置词误作脚本参数，所以做练习时也要注意这些词的相对顺序。

接下来是 `--` 的边界。解析器不把它当成一个普通未知名称，而是在分派之前停止当前一轮：

```c
/**
 * @brief 仓库补充：双横线结束本轮参数解析，返回剩余字符串地址。
 * @note 裁剪 parse_args 循环；err 保存本轮此前是否出现解析错误。
 */
args = next_arg(args, &param, &val);
if (!val && strcmp(param, "--") == 0)
    return err ?: args;
```

`start_kernel` 只在返回值既非错误也非空时，拿余串再调用 `parse_args`，这次没有内核参数表，回调改为 `set_init_arg`。该回调恢复 `name=value` 形式后始终追加到 `argv_init`；因此 `-- user_mode=lab` 中带等号的文字也是 argv 项。这里仍经过切词器，不是把余下所有字节作为单个参数复制。

```c
/**
 * @brief 仓库补充：启动首个用户程序时提交已经分开的 argv 与 envp。
 * @note 裁剪 run_init_process，省略输出 argv/envp 的调试日志。
 */
argv_init[0] = init_filename;
return kernel_execve(init_filename, argv_init, envp_init);
```

**实现原理。** `argv_init` 初始包含 `"init"`，`envp_init` 初始包含 `HOME=/` 与 `TERM=linux`；前面的分派增加或替换这些输入，最后 `kernel_execve` 建立用户程序的参数与环境。内核没有把 U-Boot 环境表直接交给该接口。第一个用户程序随后可以清理环境、处理自己的 argv 或启动其他程序，因此后代 shell 看到的环境不一定保留全部启动输入。

**可修改性说明。** 调整未知项策略会影响 sysctl、旧式参数、模块加载工具和 init，不能只以“环境里是否出现一项”为验收。修改 `--` 处理必须同时审查错误返回、容量、引号和 argv/envp 区分。要验证原始交接应使用明确控制的 init 测试程序或启动日志，不能为了测试在生产根文件系统上随意替换 init。

## 1.8\_proc\_cmdline展示保存文本而非消费结果

源码位置：[fs/proc/cmdline.c](https://github.com/nxp-imx/linux-imx/blob/dfaf2136deb2af2e60b994421281ba42f1c087e0/fs/proc/cmdline.c#L8)。`proc_cmdline_init` 注册 `cmdline` 查询文件，并记录保留命令行长度；它的 show 回调很短。

```c
/**
 * @brief 仓库补充：输出保存的命令行文本，不重新解析参数。
 * @note cmdline_proc_show 的完整函数体；函数签名见固定提交原件。
 */
seq_puts(m, saved_command_line);
seq_putc(m, '\n');
return 0;
```

**实现原理。** 读取动作使用 `saved_command_line`，不是读取 U-Boot 的持久化环境区，也不是此时再扫描 DT chosen。某个参数被拒绝、尚未由模块消费，或者仅对 init 有意义，都不会因此自动从保存字符串中消失。所以 `/proc/cmdline` 是“内核保留下来的启动文本”观察点，不是“所有已生效配置”的报告。接口可用还取决于 `CONFIG_PROC_FS` 与 proc 挂载情况。

**可修改性说明。** 若要显示参数消费状态，应另行设计消费端可观察接口，不能靠删改保存文本伪装成状态反馈。本轮核对了固定源码、已有原件 blob 与文档链接，未运行这些分支；需要实板结论时，仍须记录部署内核、最终 DTB、实际配置与运行日志。对应的只读观察步骤见 [模块导读](../navigation/P01_Linux启动参数接收与分派导读.md#1.4_用观察点定位变化发生在哪一段)。
