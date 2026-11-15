---
id: research.uboot.source_explanations.image_handoff
title: "镜像范围与Linux交接实现"
kind: source
status: evolving
domains:
  - boot
  - source_reading
---

# 第11章\_镜像范围与Linux交接实现

本页固定上游 U-Boot v2022.10、提交 `4debc57a3da6c3f4d3f89a637e99206f4cea0a96`；从 [模块导读](../navigation/P11_镜像解析与Linux交接导读.md) 按 M0～M5 阅读，整体版本见 [总索引](../navigation/README.md)。裁剪源码沿用上游 GPL-2.0+，中文 Doxygen 和行内解释为仓库补充；未展示的分支明确说明，不把片段当成可替换的完整实现。

| 当前阅读任务 | 关联入口 |
| --- | --- |
| 从镜像的地址和范围追到处理器入口 | [内存镜像如何变成 Linux 入口现场](../../../../knowledge/uboot/P18_内存镜像如何变成Linux入口现场.md) |
| 追踪环境字符串怎样越过固件边界 | [U-Boot 环境变量怎样成为 Linux 启动参数](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md) |
| 确认环境字符串的所有者与修改时机 | [环境导入、修改与保存的唯一实现](P10_自动引导选择与执行门实现.md#10.4_环境的导入修改与保存怎样分开) |

## 11.1\_M1与M2\_阶段位怎样驱动实际操作

**讲解层次：实现层，`cmd/bootm.c`、`boot/bootm.c` 与 `include/image.h`。** `do_bootm` 消费命令名，区分阶段子命令与地址/组件参数；普通完整路径向 `do_bootm_states` 传一组请求位。该函数依次检查每一位及此前返回值，并不是根据宏的数值大小自动生成执行顺序。

| 位名 | 本版数值 | 当前操作 |
| --- | --- | --- |
| `START` | `0x001` | 清空全局描述、确定校验选择、初始化范围管理 |
| `PRE_LOAD` | `0x800` | 配置适用时执行预加载检查 |
| `FINDOS` | `0x002` | 识别已有内存镜像并记录内核属性 |
| `FINDOTHER` | `0x004` | 查找 RAM 盘、DTB 及配置适用的其他组件 |
| `LOADOS` | `0x008` | 关闭有关活动并安置/解压内核 |
| `RAMDISK`、`FDT` | `0x010`、`0x020` | 相应配置下的独立安置阶段 |
| `OS_CMDLINE`、`OS_BD_T` | `0x040`、`0x080` | 操作系统特定准备；ARM Linux 回调不支持这两个独立状态 |
| `OS_PREP` | `0x100` | 处理命令行并调用操作系统准备函数 |
| `OS_FAKE_GO`、`OS_GO` | `0x200`、`0x400` | trace 假交接或真正交接 |

表中统一省略 `BOOTM_STATE_` 前缀。`PRE_LOAD` 数值最大，却在 `FINDOS` 之前执行，已经说明数值不是流水线序号。下面裁剪最初的推进部分。

```c
/**
 * @brief 仓库阅读说明：请求位先写入，随后才执行相应操作。
 * @note 裁剪 do_bootm_states；后面的装载、OS 回调与错误出口见正文。
 */
images->state |= states;
if (states & BOOTM_STATE_START)
    ret = bootm_start(cmdtp, flag, argc, argv);
if (!ret && (states & BOOTM_STATE_PRE_LOAD))
    ret = bootm_pre_load(cmdtp, flag, argc, argv);
if (!ret && (states & BOOTM_STATE_FINDOS))
    ret = bootm_find_os(cmdtp, flag, argc, argv);
if (!ret && (states & BOOTM_STATE_FINDOTHER))
    ret = bootm_find_other(cmdtp, flag, argc, argv);
```

`bootm_start` 另对全局 `images` 做 `memset`，保存环境的校验选择、初始化 LMB，并把状态设为 `START`。所以这个字段既有预先并入请求位的行为，又有开始阶段重置，不能作为事务式成功记录。子命令路径的顺序检查也不能替代参数及前阶段结果核对。

`bootm_find_os` 经 `boot_get_kernel` 从参数或默认地址取得镜像地址，`map_sysmem` 后识别格式。旧式格式读取头部并复制一份头供后续使用；FIT 路径选择配置/组件并取得载荷属性。查得的 `os.image_start/image_len` 是源载荷，`os.load` 是目的位置，`ep` 则是入口。这里没有一个统一的 NAND/MMC 文件读取调用。

M2 中 `bootm_load_os` 把源和目的映射后调用 `image_decomp`，再用 `load_end-load` 更新 `images->os.image_len`，进行缓存维护及重叠检查，成功后登记目标范围。无压缩且原地执行有专门的不重叠处理。旧式镜像返回 `BOOTM_ERR_OVERLAP` 时，当前调用者会清掉该返回值继续；其他容器被覆盖可能返回 `BOOTM_ERR_RESET`。这不是“所有重叠都安全”或“所有重叠都在写入前拒绝”的保证。

## 11.2\_booti怎样计算ARM64Image的目标地址

`cmd/booti.c` 自行处理裸 Image 的前段：可选解压、调用架构 `booti_setup`、必要时搬移、写 `images.ep/os.start/os.end` 并登记范围，然后查找其他镜像。`do_booti` 另关闭中断、设 Linux/架构类型，再进入公共的 RAM 盘及 `OS_PREP/GO` 阶段。它复用后半段，不是先把裸 Image 伪装成完整 FIT。

在 `arch/arm/lib/image.c`，`Image_header` 中本次用到以下字段。偏移是 Image 文件头内的字节位置，不是 MMIO 寄存器。

| 字段 | 偏移/宽度 | 用途 |
| --- | --- | --- |
| `text_offset` | `0x08` / 64 位 | 内核相对对齐基址的偏移 |
| `image_size` | `0x10` / 64 位 | 有效镜像大小；零值有历史兼容分支 |
| `flags` | `0x18` / 64 位 | 此函数用 bit 3 决定是否尽量保留输入所在基址 |
| `magic` | `0x38` / 32 位 | 核对 ARM64 Image 标识 `0x644d5241` |

```c
/**
 * @brief 仓库阅读说明：目标计算只决定地址和长度，不证明整段内存可写。
 * @note 裁剪 booti_setup 中已通过 magic 检查后的部分。
 */
if (ih->image_size == 0) {
    image_size = 16 << 20;       /* 旧头部的兼容假定 */
    text_offset = 0x80000;
} else {
    image_size = le64_to_cpu(ih->image_size);
    text_offset = le64_to_cpu(ih->text_offset);
}
*size = image_size;
if (!force_reloc && (le64_to_cpu(ih->flags) & BIT(3)))
    dst = image - text_offset;
else
    dst = gd->bd->bi_dram[0].start;
*relocated_addr = ALIGN(dst, SZ_2M) + text_offset;
```

例如 RAM 起点为 `0x40000000`、偏移为 `0x80000`，要求按 RAM 基址布局时得到 `0x40080000`；若输入在 `0x42080000`、bit 3 允许且不强制搬移，计算仍得 `0x42080000`。输入改成不符合该对齐关系的地址时，`ALIGN` 可能改变结果，所以“允许任意物理位置”不等于忽略 Image 的对齐合同。头部大小为零的旧格式分支也不能套用到已提供有效大小的新镜像。

函数不在这里完整证明目标长度处于所有可用 DRAM 范围内。压缩路径还需要额外工作区，其地址、大小和与其他对象的关系要独立规划；仅满足 `kernel_comp_addr_r` 的起始地址检查，不足以证明整个解压输出安全。

## 11.3\_M3\_设备树位置和内容怎样一起改变

**讲解层次：实现层，`arch/arm/lib/bootm.c`、`boot/image-board.c`、`boot/image-fdt.c`。** ARM Linux 准备路径在 `OF_LIBFDT`、`LMB` 和有效树长度条件下进入 DTB 准备，否则按配置使用 ATAGS 或报错。不能把 ARM32 的 ATAGS 退路写成 ARM64 Linux 的通用入口协议。

### 11.3.1\_先安置参数树再修改树中的字节

原件入口是 [ARM Linux 准备函数](../upstream/v2022.10/arch/arm/lib/bootm.c)、[image_setup_linux](../upstream/v2022.10/boot/image-board.c) 和 [DTB 安置及修订](../upstream/v2022.10/boot/image-fdt.c)。`images.ft_addr` 保存树的地址；它不是环境变量表的地址，也不是 `bootargs` 字符串地址。下面的二级指针让安置函数能够更换这个地址字段。

```c
/**
 * @brief 仓库阅读说明：DTB 地址通过 images 内字段的地址传递，安置可更新它。
 * @note 裁剪 image_setup_linux；省略保留区登记及可选命令行分配。
 */
ulong of_size = images->ft_len;
char **of_flat_tree = &images->ft_addr;
struct lmb *lmb = &images->lmb;
/* 前面先处理已有保留记录和配置适用的命令行范围。 */
if (CONFIG_IS_ENABLED(OF_LIBFDT)) {
    ret = boot_relocate_fdt(lmb, of_flat_tree, &of_size);
    if (ret)
        return ret;
}
if (CONFIG_IS_ENABLED(OF_LIBFDT) && of_size) {
    ret = image_setup_libfdt(images, *of_flat_tree, of_size, lmb);
    if (ret)
        return ret;
}
```

`of_size` 是局部变量，`of_flat_tree` 却指向描述对象里的地址字段；不要看到局部长度变化，就假设每处都同步写回 `images.ft_len`。安置函数在普通路径分配并 `fdt_open_into`，在 `fdt_high=~0UL` 路径原地扩展总长度并登记范围，代码明确假定原树后有可用余量。

`fdt_high` 的其他非零值是分配上界，不是要求 DTB 恰好放到该数值；零值进入不指定上界的 LMB 分配。未设置时，函数结合 `bootm_low`、映射范围和 DRAM bank 搜索空间。安置成功后 `*of_flat_tree = of_start` 更新的就是 `images.ft_addr`。所以加载时的 `fdt_addr_r` 与最终交接指针不能无条件画成同一个地址。

### 11.3.2\_fdt\_chosen复制字符串而不是传递环境指针

`image_setup_libfdt` 先处理根节点，再调用 [common/fdt_support.c](../upstream/v2022.10/common/fdt_support.c) 中的 `fdt_chosen`。后者找到或创建 `/chosen`，通过板级弱钩子取命令行，再写入树。以下是同一实现簇的必要裁剪，随机种子、版本属性与标准输出修订不影响本处的字符串复制关系，因此不展开。

```c
/**
 * @brief 仓库补充阅读说明：默认取环境值，板实现可以替换这个来源。
 * @return 环境拥有的字符串指针；变量不存在时为 NULL。
 */
__weak char *board_fdt_chosen_bootargs(void)
{
    return env_get("bootargs");
}

/**
 * @brief 仓库补充阅读说明：fdt_chosen 的命令行裁剪。
 * @note 此前已校验 FDT 头并创建 chosen 节点；此后还有其他属性修订。
 */
str = board_fdt_chosen_bootargs();
if (str) { /* 检查指针存在；不是检查首字符非零 */
    err = fdt_setprop(fdt, nodeoffset, "bootargs", str, strlen(str) + 1);
    if (err < 0) {
        printf("WARNING: could not set bootargs %s.\n", fdt_strerror(err));
        return err;
    }
}
```

`env_get` 的查表及返回指针的生命期见 [环境读取实现](P10_自动引导选择与执行门实现.md#10.4_环境的导入修改与保存怎样分开)。`strlen(str) + 1` 把结尾 NUL 也计入长度。随后 [scripts/dtc/libfdt/fdt_rw.c](../upstream/v2022.10/scripts/dtc/libfdt/fdt_rw.c) 的 `fdt_setprop` 先取得树内属性空间，再执行以下复制：

```c
/**
 * @brief 仓库补充阅读说明：fdt_setprop 的属性空间申请与字节写入。
 * @note 省略最终 return 0；本段中的 prop_data 是 DTB 内部地址。
 */
err = fdt_setprop_placeholder(fdt, nodeoffset, name, len, &prop_data);
if (err)
    return err;
if (len)
    memcpy(prop_data, val, len); /* 从环境字符串复制到独立的树内属性 */
```

`fdt_setprop_placeholder` 为已有属性调整长度，或为缺失属性添加存储空间；它不够空间时返回错误，复制不会执行。这里把树的块移动和字符串表管理作为 libfdt 内部实现边界，不展开其分配算法。关键结果是 **DTB 中保存一份字节副本**，没有保存 `env_htab`、`env_entry` 或字符串的 U-Boot 指针。修改环境中的字符串不会自动修改已经准备好的 DTB；正常完整引导会在准备阶段重新取值并写树。

```mermaid
flowchart LR
    E["U-Boot RAM：env_htab 中 bootargs 的字符串"] -->|"env_get 返回借用指针"| H["board_fdt_chosen_bootargs"]
    H -->|"str 与 strlen 加一"| C["fdt_chosen / fdt_setprop"]
    I["全局 images.ft_addr"] -->|"指向当前参数树"| D["DTB：/chosen/bootargs 属性字节"]
    C -->|"memcpy 写入字节副本"| D
    I -->|"GO 时取最终地址"| R["ARM64 x0 / ARM32 r2"]
    R -->|"入口寄存器提供物理地址"| K["Linux 扫描该 DTB"]
```

该图的两个存储地址属于不同对象：环境表由 U-Boot 环境代码管理；DTB 的范围由镜像准备路径安置、修订并交给内核。操作系统不会沿箭头反向查询环境表。

| 默认钩子或板钩子的返回值 | `fdt_chosen` 对已有属性的动作 |
| --- | --- |
| `NULL` | 不写也不删除；DTB 原有 `bootargs` 可以保留 |
| 指向非空字符串 | 以包括 NUL 的新字节替换或创建属性 |
| 指向空字符串 `""` | 写入一个 NUL 字节，属性内容变为空字符串 |

因此“没设环境变量”与“让最终命令行为空”不是同一操作。C API `env_set("bootargs", "")` 在本版删除变量，默认钩子随后返回 `NULL`；不要据此推断它会清空 DTB 原值。交互命令缺少值参数时也走删除路径；带引号的空实参是否仍存在，要结合使用的命令解析器判断。

### 11.3.3\_写入前后仍有哪些路径会改变结果

首先检查 [boot/bootm.c](../upstream/v2022.10/boot/bootm.c) 的调用处，而不只看帮助函数名称。`do_bootm_states` 在 `OS_PREP` 分支先调用 `bootm_process_cmdline_env(images->os.os == IH_OS_LINUX)`，再调用架构 Linux 准备函数。`booti` 同样进入这段公共代码。

```c
/**
 * @brief 仓库补充阅读说明：Linux 路径传入的 flags 是布尔值 1。
 * @note 裁剪 do_bootm_states 的 OS_PREP 分支；失败会进入其错误出口。
 */
ret = bootm_process_cmdline_env(images->os.os == IH_OS_LINUX);
if (ret) {
    printf("Cmdline setup failed (err=%d)\n", ret);
    ret = CMD_RET_FAILURE;
    goto err;
}
ret = boot_fn(BOOTM_STATE_OS_PREP, argc, argv, images);
```

[include/bootm.h](../upstream/v2022.10/include/bootm.h) 定义 `BOOTM_CL_SILENT = 1`、`BOOTM_CL_SUBST = 2`。这条固定版本路径只请求 SILENT，**没有请求 SUBST**。不能因为配置了 `CONFIG_BOOTARGS_SUBST`，或看到帮助函数内部具有变量替换分支，就说这里一定展开残留的 `${name}`；实际展开还要求 `CONFIG_CMDLINE` 和 `BOOTM_CL_SUBST` 位。脚本执行时由命令解析器做的展开是另一个时刻。

环境帮助函数有工作需要时，会把 `bootargs` 复制到临时缓冲区，处理后经 `env_set` 写回环境。静默修订需要 `CONFIG_SILENT_CONSOLE` 开启且 `CONFIG_SILENT_U_BOOT_ONLY` 关闭，再由 `silent_linux` 的 yes/no 或未设置时的 `GD_FLG_SILENT` 决定是否执行。执行时会把找到的控制台参数改成 `console=`，没有匹配项时追加它；原命令行为空时生成 `console=`。所以在这个配置分支中，即使最初没有 `bootargs`，准备阶段也可能创建它。分配失败、过长或处理失败会阻止继续进入 OS 准备，不能把“曾经 printenv 正确”当作最终写树成功的证据。

其次，`board_fdt_chosen_bootargs` 自身可被板实现覆盖。最后，`image_setup_libfdt` 在 `fdt_chosen` **之后** 还执行架构修订、OP-TEE/网络等适用修订、`ft_board_setup`、`ft_system_setup` 和事件钩子；`boot_prep_linux` 末尾还有 `board_prep_linux`。这些入口意味着通用 `fdt_chosen` 的结果并非板级最后写入结果的保证。`CONFIG_OF_BOARD_SETUP` 开启时，`skip_board_fixup=1` 只跳过该处板级修订，不能跳过全部树准备。

```mermaid
sequenceDiagram
    autonumber
    participant B as do_bootm_states
    participant E as env_htab
    participant A as boot_prep_linux
    participant D as images.ft_addr 指向的 DTB
    participant K as Linux 入口
    B->>E: M3 前按 SILENT 配置处理并写回 bootargs
    B->>A: OS_PREP
    A->>D: image_setup_linux 安置树并更新 ft_addr
    A->>E: fdt_chosen 经板钩子取得字符串
    alt 钩子返回有效指针
        A->>D: fdt_setprop 复制含 NUL 的属性值
    else 钩子返回 NULL
        A->>D: 保留已有 bootargs
    end
    A->>D: 按配置执行后续修订钩子
    alt PREP 成功
        A-->>B: 参数准备完成
        B->>K: M4 清理后 M5 以 x0 或 r2 传最终 DTB 地址
    else PREP 失败
        A-->>B: 返回错误
        Note over B,K: 本次不进入正常 GO 交接
    end
```

步骤 3 更新树的位置，步骤 4～6 决定是否写入文本，步骤 7 的后续修订仍可能改变属性。准备成功才继续步骤 8～9，失败分支不会进入正常 GO。**可修改性说明：** 新增参数必须选定唯一的写入时刻，并核对其后所有可覆盖路径。若改 `fdt_chosen` 的空值策略，必须分别验证 NULL、空串、既有属性及空间不足；若改命令行处理，必须核对调用者实际 flags、静默配置与两种镜像命令；若改 DTB 安置，必须维持可写空间、LMB 保留和最终 `images.ft_addr` 的一致性。不要把环境指针存入 DTB 当作属性值，也不要在准备后继续只改原加载地址而以为内核会读它。以上为原件核对，未作为实际板执行树修订的记录。

`arch/arm/lib/bootm-fdt.c::arch_fixup_fdt` 按板 DRAM 信息更新内存范围，按配置调用 spin-table 或 PSCI 修订。固定版 `spin_table_update_dt` 先确认各 CPU 节点已经采用 spin-table，再写同一个共享释放单元地址及等待区保留记录，不负责把 PSCI 节点转换成 spin-table。共享状态的读取和释放协议见 [等待核与内存保留](P06_ARM入口与异常向量实现.md#6.4_等待核怎样消费共享释放地址)。

## 11.4\_M4与M5\_准备跳转和返回不是同一个结果

`boot/bootm_os.c` 的配置表把 Linux 类型映射到架构 `do_bootm_linux`；未编入相关处理器时没有可用回调。ARM 实现明确区分 PREP 与 GO。

```c
/**
 * @brief 仓库阅读说明：不同 flag 调用同一个 Linux 处理器的不同阶段。
 */
int do_bootm_linux(int flag, int argc, char *const argv[],
                   bootm_headers_t *images)
{
    if (flag & BOOTM_STATE_OS_BD_T || flag & BOOTM_STATE_OS_CMDLINE)
        return -1;
    if (flag & BOOTM_STATE_OS_PREP) {
        boot_prep_linux(images);
        return 0;
    }
    if (flag & (BOOTM_STATE_OS_GO | BOOTM_STATE_OS_FAKE_GO)) {
        boot_jump_linux(images, flag);
        return 0;
    }
    boot_prep_linux(images);
    boot_jump_linux(images, flag);
    return 0;
}
```

参数准备和最终跳转是分开的调用，不是这个函数每次都完整执行两者。`boot_jump_linux` 的 ARM64 分支先调用 `announce_and_cleanup(fake)`；其中打印提示、移除配置适用的设备，再执行 `cleanup_before_linux`。即使 fake 非零，这段清理也会运行；只有其后的实际执行状态交接被 `if (!fake)` 跳过。fake 因此不是无副作用的“只读预览”。

正常 ARM64 路径按配置准备 PSCI，调用 `do_nonsec_virt_switch` 唤醒次级核并处理数据缓存，再更新次级核架构信息，最后通过 EL 切换帮助器进入内核或 `switch_to_el1`。传给 ARM64 内核的是最终 DTB 地址和三个零。帮助器读取当前 EL，不保证每次都有实际 EL3→EL2 转换；32 位内核分支的参数与执行状态另有处理。

| Linux 入口形式 | 本版 U-Boot 交接的参数 | 字符串所在位置 |
| --- | --- | --- |
| AArch64 Linux | `x0 = images.ft_addr`，`x1/x2/x3 = 0` | 最终 DTB 的 `/chosen/bootargs` |
| ARM32，选择有效 DTB | `r0 = 0`，`r1 = machid`，`r2 = images.ft_addr` | 最终 DTB 的 `/chosen/bootargs` |
| ARM32，选择 ATAGS | `r0 = 0`，`r1 = machid`，`r2 = gd->bd->bi_boot_params` | 标签列表中的 `ATAG_CMDLINE`，要求相关配置开启 |

ARM32 的 `machid` 默认来自板信息，可被合法的十六进制环境值覆盖。ATAGS 准备由 `setup_start_tag` 把静态写指针 `params` 指向 `bi_boot_params`，随后按配置写各类标签；`setup_commandline_tag` 从环境取得的命令行复制到标签载荷，并推进写指针。它先跳过前导空格，输入为空指针或跳过后只剩 NUL 时不生成命令行标签。末尾 `setup_end_tag` 写结束标记。该分支没有调用 `fdt_chosen`，不能把它画成先写 DTB 再转换成 ATAGS；AArch64 Linux 也不能借用这一历史 ARM32 协议来免除 DTB 要求。

这些寄存器提供的是 **参数载体地址**，不是把每个环境变量分别塞进一个寄存器。Linux 随后怎样复制命令行、应用内建命令行策略并把参数交给消费者，继续沿 [参数交接正文](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md) 阅读；U-Boot 入口准备成功并不证明内核采用了所有字符串。

默认 ARMv8 `cleanup_before_linux` 调板清理、关闭中断、关闭并失效 I-cache，再关闭 D-cache 并失效；其缓存实现的效果和板覆盖都必须一起核对。`start.S` 的弱 `smp_kick_all_cpus` 在相应 GIC 配置下发送 SGI 0，否则返回；平台可覆盖它，不能仅凭调用名就断言所有次级核已经开始执行 Linux。

最后追踪 `boot_selected_os`，才能理解为什么“回调返回 0”仍可能要求复位。

```c
/**
 * @brief 仓库阅读说明：正常 OS 交接不应返回，允许返回的类型单独列出。
 */
int boot_selected_os(int argc, char *const argv[], int state,
                     bootm_headers_t *images, boot_os_fn *boot_fn)
{
    arch_preboot_os();
    board_preboot_os();
    boot_fn(state, argc, argv, images); /* 此处没有采纳回调的整数返回值 */
    if (images->os.type == IH_TYPE_STANDALONE ||
        IS_ENABLED(CONFIG_SANDBOX) || state == BOOTM_STATE_OS_FAKE_GO)
        return 0;
    bootstage_error(BOOTSTAGE_ID_BOOT_OS_RETURNED);
    /* 裁剪调试输出。 */
    return BOOTM_ERR_RESET;
}
```

普通目标上的 Linux GO 返回会走 `BOOTM_ERR_RESET`，`do_bootm_states` 的错误出口调用 `do_reset`。恢复中断标志也不等于把已停止设备、已覆盖内存和所有钩子副作用回滚。因此失败后是否可重试要看发生阶段和实际副作用，不能承诺所有错误都能回到完整可用的提示符。
