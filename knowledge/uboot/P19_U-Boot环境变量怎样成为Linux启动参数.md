---
id: knowledge.uboot.kernel_parameters
title: "U-Boot环境变量怎样成为Linux启动参数"
kind: concept
status: evolving
domains:
  - boot
  - embedded
  - kernel
---

# 第19章\_U-Boot环境变量怎样成为Linux启动参数

[上一章](P18_内存镜像如何变成Linux入口现场.md#18.2_同一份镜像为何需要源地址加载地址和入口地址) 已经把镜像安置和参数准备放进 M0～M5 周期：U-Boot 准备 DTB，再把它的地址交给 Linux。现在沿一条更具体的线索追下去。在 U-Boot 中修改 `bootargs`，为什么 Linux 后来能显示新参数？它收到的是变量表、字符串指针，还是另一份字节？若看到新文本却没有得到预期行为，断点又可能在哪一侧？

本章依赖 [当前环境与持久环境的区别](P17_自动引导如何选择命令与保留维护入口.md#17.1.2_本次可读取的环境从哪里来)，追踪一次普通 ARM64 DT 启动。先解释通用交接模型，再分别用 U-Boot v2022.10 与 NXP Linux 6.12.20 的固定源码核对两端。这是协议两端的取证，不宣称这两个版本已在某块板上配套运行；ARM32 的不同入口在同一问题下比较。

## 19.1\_同一张环境表中的变量为什么有不同去向

**讲解层次：概念层，配置的消费者与交接载体。** 假设当前 U-Boot 环境里有 `bootcmd`、`kernel_addr_r`、`fdt_addr_r` 和 `bootargs`。这些值都是 U-Boot 管理的字符串；变量名的意义来自读取它的代码，变量表本身不会把所有条目自动发布给另一个程序。

例如，启动脚本读取 `kernel_addr_r`，把它解释成装载内核的地址；读取 `fdt_addr_r`，把它解释成 DTB 的装载地址。文件进入这些范围之后，引导命令还可能搬移字节。Linux 需要的是最后有效的内核与 DTB，而不是学习 U-Boot 曾把某个地址叫作什么。`bootcmd` 保存待执行命令，它的消费者也是 U-Boot 命令路径。

`bootargs` 承担另一项职责：保存准备交给 Linux 的命令行文本。比如 `console=ttyS0,115200 root=/dev/mmcblk0p2 rootwait` 同时给出控制台与根文件系统选择。这里的设备名只是说明文本形态，不能直接作为 i.MX6ULL 或 RK3566 的通用板配置。固件和内核必须约定一个双方都能识别、交接后仍有效的载体，才能让这些文本越过程序边界。采用设备树启动协议时，这个载体就是最终 DTB 中的 `/chosen/bootargs` 属性。

`/chosen` 是树中保存本次启动选择的节点，`bootargs` 是其中一个字符串属性。它与 U-Boot 环境变量恰好同名，却是 **不同内存对象中的两份字节**。DTB 是扁平设备树的二进制表示，包含头部、节点结构和属性数据；内核能从它的起点按格式找到这个属性，不必认识 U-Boot 的环境哈希表。

![U-Boot环境字符串经DTB进入Linux的对象与地址关系](../../assets/images/uboot/bootargs_to_kernel.svg)

> **图形阅读建议：** 使用我们维护的 [TyporaCode](https://github.com/FormingSystem/typora_code) 阅读时，可双击 SVG 或悬停选择“全屏查看”，再适应宽度、缩放和拖动；GitHub 也可显示这个标准 SVG。

图中实线表示字节的读取或复制，虚线表示地址与控制依赖。沿中间一条实线看：当前环境字符串先变成 DTB 属性，Linux 再把属性取入自己的命令行缓冲区。沿下面的虚线看：寄存器只交出 DTB 的地址。两条线一起才解释了“既没有把整张变量表送过去，也没有丢掉参数”。

| 在固件里看到的名称 | 谁消费它 | 与 Linux 的关系 |
| --- | --- | --- |
| `bootcmd` | 自动引导与命令解释器 | 执行结果可能是启动 Linux，文本本身不自动成为内核参数 |
| `kernel_addr_r`、`fdt_addr_r` | 采用这些约定的装载脚本 | 影响对象放置；最终地址可能经过搬迁更新 |
| `bootargs` | Linux 参数准备路径或板级钩子 | 选定的文本可以被写入 `/chosen/bootargs` |
| `fdt_high` | DTB 安置逻辑 | 约束搬迁；不是 Linux 命令行参数 |
| 自定义 `board_note` | 只有显式读取它的脚本或代码 | 不存在消费者时，设置它不会改变 Linux |

如果确实需要把 `board_note` 的值交给内核，可以让脚本把它组合进 `bootargs`，也可以定义适合硬件描述或驱动协议的 DT 属性。两种方案都需要接收方按约定读取。随意给设备树增加一个属性，并不会凭空产生认识它的驱动；把名字拼进命令行，也不保证内核有处理这个名字的函数。

## 19.2\_从当前字符串到最终设备树经历了什么

**讲解层次：实现层，U-Boot v2022.10 的普通 Linux DT 路径。** 从 [U-Boot 源码总索引](../../research/source_reading/uboot/navigation/README.md#1.1_从读者问题选择模块) 进入 [镜像交接模块导读](../../research/source_reading/uboot/navigation/P11_镜像解析与Linux交接导读.md)，可以把这一段定位在上一章的 M3。M3 准备的是将要交出去的 DTB，可能已经从文件装载地址搬到了新的范围；它不等同于 U-Boot 自己使用的控制设备树。

### 19.2.1\_先确定写哪棵树再确定写哪些字节

U-Boot 的控制设备树帮助自身发现设备和读取配置，常见的 `fdtcontroladdr` 指向这类对象。启动 Linux 时选中的工作 DTB 则来自启动命令的参数、FIT 所选组件或相应板级路径。二者可能来自相关描述，角色仍必须分别确认。`fdt addr` 选择命令操作的工作树；不能仅因为控制树地址看起来有效，就拿它替代内核所需的树。

普通准备路径把本次 DTB 地址记在 `images.ft_addr` 中；`images` 是上一章的引导描述对象。搬迁和修订完成后，最终交接从这个对象取地址，因而初始 `fdt_addr_r` 不能充当永远不变的最终指针。每次修订还要保证树可写、容量足够，并避免与内核、初始 RAM 盘及固件仍在使用的内存重叠。

在这份树上，`fdt_chosen` 找到或创建 `/chosen`，调用板级钩子取得参数文本。默认的 `board_fdt_chosen_bootargs` 使用 `env_get("bootargs")` 读取 **当时的当前环境**。得到有效字符串指针后，libfdt 的属性写入操作复制字符串及末尾 NUL 字节；DTB 不会保存一根指向环境表内部字符串的 C 指针。NUL 是字符串结束的零字节，因此空字符串属性仍占一个数据字节。

复制完成后再改原字符串，不会反向更新树内的副本。普通一次性启动命令通常连续准备和跳转，不留人工插入命令的窗口；调试分阶段流程时，必须知道修改发生在复制前还是复制后。`env save` 也不参与这条字节复制，它解决的是下一次启动怎样恢复环境。当前引导读取 RAM 中的值，**本次参数生效不要求先保存环境**。[唯一实现讲解](../../research/source_reading/uboot/source_explanations/P11_镜像范围与Linux交接实现.md#11.3_M3_设备树位置和内容怎样一起改变) 保存具体函数与错误传播。

变量不存在时会怎样？默认钩子返回空指针，`fdt_chosen` 跳过属性写入，已有 DTB 中的 `bootargs` 因此可能继续保留。若板级钩子返回一个有效指针，而它指向空字符串，则会写入一个 NUL 字节，把属性改为空串。这是“没有提供新值”与“明确提供空值”的区别。交互命令 `env set bootargs` 省略值表示删除变量；不能把它当成可靠清空最终属性的操作，也不要用受命令解析器影响的空引号来推测底层钩子的返回值。

默认环境不是唯一写入者。板级钩子可以选择别的文本，后续板级修订可以再改树；启用相应静默配置的路径还可能改写 `console=`。启动脚本也可能在你手工设置之后重新构造 `bootargs`。在此固定版本，普通 `bootm` 与 `booti` 进入公共准备时传给命令行帮助器的是静默处理标志；不能仅看 `BOOTARGS_SUBST` 配置或函数名，就断言残留的 `${name}` 会再次自动展开。一般应在脚本解释阶段明确生成最终文本，再检查真正的调用分支。

### 19.2.2\_在主机上观察一次真实的DTB属性复制

先把板级脚本拿开，只验证上一节最关键的内存关系。本实验使用真实的 libfdt 库建立 DTB，教学包装函数只保留“指针存在才写属性”的决策。程序依次复制文本、改动源缓冲区、传入空指针、传入空字符串，最后收紧树容量并故意写入过长值。

以下完整程序已经保存在仓库的 [bootargs_copy.c](../../labs/system_software/uboot/bootargs_transfer/bootargs_copy.c)。其中 `blob` 是 DTB 存储区，`current_env` 只模拟已取出的环境字符串，不模拟 U-Boot 环境后端。`FDT_ERR_NOSPACE` 是库定义的容量不足错误码；`EXIT_FAILURE` 与 `EXIT_SUCCESS` 是标准 C 程序的失败、成功退出常量。先预测：把源字符串的 A 改成 B 后，树里应当是哪一个？

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libfdt.h>

static void require_ok(int result, const char *operation)
{
    if (result < 0) {
        fprintf(stderr, "%s: %s\n", operation, fdt_strerror(result));
        exit(EXIT_FAILURE);
    }
}

/* 教学裁剪：只复现默认钩子返回值非空时写属性的决策。 */
static int copy_bootargs(void *blob, int chosen, const char *value)
{
    if (value == NULL)
        return 0;
    return fdt_setprop_string(blob, chosen, "bootargs", value);
}

static void expect_value(const void *blob, int chosen,
                         const char *expected, const char *stage)
{
    int length = 0;
    const char *value = fdt_getprop(blob, chosen, "bootargs", &length);

    if (value == NULL || length != (int)strlen(expected) + 1 ||
        memcmp(value, expected, (size_t)length) != 0) {
        fprintf(stderr, "%s: unexpected property\n", stage);
        exit(EXIT_FAILURE);
    }
    printf("%s: length=%d value=[%s]\n", stage, length, value);
}

int main(void)
{
    _Alignas(8) unsigned char blob[1024];
    char current_env[] = "console=ttyS0,115200 labflag=A";
    char too_long[256];
    int chosen;
    int result;

    /* libfdt 创建真实的扁平设备树，不是自定义的字符串容器。 */
    require_ok(fdt_create_empty_tree(blob, sizeof(blob)), "create tree");
    chosen = fdt_add_subnode(blob, 0, "chosen");
    require_ok(chosen, "add chosen");
    require_ok(copy_bootargs(blob, chosen, current_env), "copy property");

    /* 改动源缓冲区，树内已经复制的字节仍是 A。 */
    current_env[strlen(current_env) - 1] = 'B';
    expect_value(blob, chosen, "console=ttyS0,115200 labflag=A", "copied");
    require_ok(copy_bootargs(blob, chosen, NULL), "missing input");
    expect_value(blob, chosen, "console=ttyS0,115200 labflag=A", "missing");
    require_ok(copy_bootargs(blob, chosen, ""), "empty input");
    expect_value(blob, chosen, "", "empty");

    /* pack 收紧 DTB 的 totalsize；仍有大数组不表示树允许使用尾部。 */
    require_ok(copy_bootargs(blob, chosen, "old"), "restore property");
    require_ok(fdt_pack(blob), "pack tree");
    memset(too_long, 'X', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    result = copy_bootargs(blob, chosen, too_long);
    if (result != -FDT_ERR_NOSPACE) {
        fprintf(stderr, "expected NOSPACE, got %d\n", result);
        return EXIT_FAILURE;
    }
    printf("full: %s\n", fdt_strerror(result));
    expect_value(blob, chosen, "old", "unchanged");
    return EXIT_SUCCESS;
}
```

`copy_bootargs` 调用的 `fdt_setprop_string` 真正修改 `blob`；`expect_value` 再从树中查回属性，以长度和字节内容共同核对结果。`_Alignas(8)` 让存储区按 8 字节对齐。`fdt_pack` 最后收紧 DTB 头部声明的总大小，所以即使外层 C 数组仍有 1024 字节，库也不能擅自把尾部当成可用容量。这正对应上一章“实际内存范围”和“树声明的可写空间”必须同时成立的约束。

操作路线是 **取固定版依赖 → 编译并运行 → 修改一个条件再预测**。下面采用主机 Bash、`curl` 和 C11 编译器；位置均为本仓库根目录。先创建忽略的构建目录，再从 U-Boot 的固定提交取 libfdt 原件：

```bash
# 位置：linux-note 仓库根目录；主机 Bash，联网并具有 curl。
mkdir -p .cache/bootargs_transfer/libfdt
source_base=https://raw.githubusercontent.com/u-boot/u-boot/4debc57a3da6c3f4d3f89a637e99206f4cea0a96/scripts/dtc/libfdt
for source_file in fdt.c fdt_ro.c fdt_rw.c fdt_sw.c fdt_wip.c \
    fdt_empty_tree.c fdt_strerror.c fdt_addresses.c \
    fdt.h libfdt.h libfdt_internal.h libfdt_env.h; do
    curl --fail --location "$source_base/$source_file" \
        --output ".cache/bootargs_transfer/libfdt/$source_file" || break
done
```

`source_base` 固定库的版本，不跟随分支变化；循环中的 `.c` 是库实现，`.h` 是接口与内部声明。任何下载失败都应先修复或重取该文件，再继续编译，不能把不完整目录当作可用依赖。依赖保持上游许可和原始内容，实验不修改它们。

进入第二步，分别编译教学程序和第三方库，再连接为主机可执行文件：

```bash
# 位置：linux-note 仓库根目录；依赖已完整下载，cc 为主机 C 编译器。
cc -std=c11 -Wall -Wextra -Werror -I .cache/bootargs_transfer/libfdt \
    -c labs/system_software/uboot/bootargs_transfer/bootargs_copy.c \
    -o .cache/bootargs_transfer/bootargs_copy.o
cc -std=c11 -I .cache/bootargs_transfer/libfdt \
    .cache/bootargs_transfer/bootargs_copy.o \
    .cache/bootargs_transfer/libfdt/*.c -o .cache/bootargs_transfer/bootargs_copy
.cache/bootargs_transfer/bootargs_copy
```

第一条命令对自有实验启用警告并将警告视作错误；第二条使用同一套头文件连接库实现。没有进行 ARM 交叉编译，也没有准备可启动的内核或固件。Windows MinGW 主机编译运行所得结果如下；相同代码在其他宿主应核对相同关系：

```text
copied: length=31 value=[console=ttyS0,115200 labflag=A]
missing: length=31 value=[console=ttyS0,115200 labflag=A]
empty: length=1 value=[]
full: FDT_ERR_NOSPACE
unchanged: length=4 value=[old]
```

`copied` 仍为 A，证明 DTB 没有引用后来已变成 B 的源缓冲区；`missing` 保留旧值，`empty` 写入一字节空串。`full` 是预期容量错误；`unchanged` 说明本例失败没有覆盖旧属性，不能把这个局部结果外推为所有修订链都具备事务回滚。

第三步只改一个条件：在传入 `NULL` 的那一行改传 `current_env`，并把紧邻 `missing` 的预期文本改为结尾 B。重新编译，应只让 `missing` 变成 B。理解后恢复这两处教学原文。另可在实验副本中去掉 `fdt_pack`，保持其余条件不变；这时有容量写入长串，程序将报告没有出现预期 `NOSPACE`，说明实验失败条件来自头部容量约束。恢复 `fdt_pack` 即可回到原结果。这些观察验证 DTB 字节操作，不能替代 U-Boot 板级路径或 Linux 的真实启动实验。

## 19.3\_处理器传地址以后Linux怎样把参数取进来

**讲解层次：概念到实现的映射，ARM 启动协议与 Linux 6.12.20。** 树已经准备好，仍需让新程序知道从哪里找。普通 ARM64 DT 入口规定 `x0` 保存 **DTB 的物理起点**，`x1`～`x3` 为零。它既不是 `bootargs` 字符串的地址，也不是 U-Boot 环境表的地址。内核入口、执行状态、缓存和中断条件仍按上一章准备；这里只放大参数通道。[AArch64 启动协议的“Setup the device tree / Call the kernel image”](https://docs.kernel.org/6.12/arch/arm64/booting.html) 规定树的位置约束与寄存器合同。

ARM32 Linux 的普通 DT 启动使用 `r0=0`、`r1=机器类型值`、`r2=DTB物理地址`。旧式 ATAGS 路径中的 `r2` 则指向标签表，命令行放在 `ATAG_CMDLINE` 标签中；ATAGS 是另一种携带启动信息的格式，不是 DTB 的节点。接收方须按相应格式识别，不能把 ARM64 的 `x0` 图照搬到 i.MX6ULL。是否支持旧标签路径，还取决于实际内核与固件配置。

本章不新增另一套独立阶段号。下表沿用 [M0～M5 公共周期](P18_内存镜像如何变成Linux入口现场.md#18.2_同一份镜像为何需要源地址加载地址和入口地址)，把 M5 之后明确归给接收方。

| 时间位置 | 数据与地址由谁保存 | 接下来谁读 |
| --- | --- | --- |
| M3 参数准备 | U-Boot 把文本复制到最终 DTB，更新 `images.ft_addr` | 最后交接路径取树的最终地址 |
| M5 交接瞬间 | ARM64 `x0` 保存 DTB 物理地址 | Linux 早期汇编保存输入参数 |
| M5 之后，内核早期建立自身环境 | ARM64 路径留下 DTB 地址，建立访问条件；`setup_arch` 进入设备树扫描 | `/chosen` 扫描器取得属性 |
| 内核命令行建立 | `boot_command_line` 等内核自有缓冲区保存选定文本 | 早期、普通和初始化阶段的参数处理路径 |
| 内核留存与用户态观察 | `saved_command_line` 留存命令行文本；解析用可修改副本 | `/proc/cmdline` 展示留存值，参数处理器消费各自副本 |

Linux 早期汇编不能马上使用普通 C 运行环境，所以先保存入口参数，再建立后续 C 路径需要的条件。ARM64 的架构初始化最终映射并扫描 DTB，公共设备树代码找到 `/chosen`，把启动参数复制进 `boot_command_line`。这时即使 U-Boot 的旧环境存储区以后被复用，内核也不再需要访问它。相反，若交接前 DTB 已被解压输出覆盖，仅仅让 `x0` 数值“看起来正确”救不了内容损坏。具体对应 [ARM64 地址接收](../../research/source_reading/boot_parameters/source_explanations/P01_Linux启动参数接收与分派实现.md#1.2_ARM64怎样保留并验证DTB地址) 与 [OF 属性复制](../../research/source_reading/boot_parameters/source_explanations/P01_Linux启动参数接收与分派实现.md#1.3_OF怎样复制bootargs并应用配置) 两个实现簇。

接收实现固定在 NXP 官方 Linux `lf-6.12.20-2.0.0` 的提交 `dfaf2136deb2af2e60b994421281ba42f1c087e0`。从 [Linux 启动参数源码总索引](../../research/source_reading/boot_parameters/navigation/README.md) 和 [接收与分派模块导读](../../research/source_reading/boot_parameters/navigation/P01_Linux启动参数接收与分派导读.md) 可查两种架构的具体入口。ARM64 路径是固定源码的静态核对；不能拿 ARM32 工作树的生成配置当作 ARM64 已运行的证据。

```mermaid
sequenceDiagram
    autonumber
    participant E as U-Boot 当前环境
    participant U as U-Boot Linux准备与交接
    participant D as 最终DTB内存
    participant A as Linux架构入口
    participant P as Linux参数解析器
    U->>E: M3 读取当时的 bootargs
    E-->>U: 文本指针或未设置
    U->>D: 指针有效时复制 bootargs 属性
    Note over U,D: 空指针保留已有属性；板钩子可能改变结果
    U->>A: M5 跳转，ARM64 x0 指向最终 DTB
    A->>A: 保存地址并建立访问条件
    A->>D: 扫描 chosen 的 bootargs
    D-->>A: 属性中的字节
    A->>P: 按编译策略建立内核命令行副本
    P->>P: 早期与普通参数按名称分派
```

步骤 3 解决“携带什么”，步骤 4 解决“到哪里找”，步骤 8 才形成内核自己的命令行。内核还允许通过 `CONFIG_CMDLINE` 编入文本，为没有收到有效命令行的场景提供默认值，或按明确配置强制指定值。因此步骤 7 的 DT 属性不必与最后的命令行逐字相同。

在本版 ARM64 配置中，默认策略为：DT 属性非空时使用它，未提供有效文本时使用编译内置文本；启用 `CONFIG_CMDLINE_FORCE` 则使用内置文本覆盖外来值。ARM64 这里没有可直接选择的 `CONFIG_CMDLINE_EXTEND` 选项。ARM32 有扩展配置，但还要看数据来自 DT 还是 ATAGS：固定版公共 DT 路径先放 DT 文本再追加内置文本，旧 ATAGS 路径则在内置文本之后追加标签文本。不能把一段公共代码能编译的分支当成所有架构都可选的菜单项，也不能据拼接顺序宣布所有重复参数都“后一个胜出”；重复值由各自处理函数决定。

接收缓冲区还有容量边界。公共 DT 扫描使用有界字符串复制，受属性长度与架构的 `COMMAND_LINE_SIZE` 限制；过长文本可能截断，不能因为固件打印出了完整字符串，就断言内核收到全部尾部参数。组合内置文本时也要核对剩余空间。

## 19.4\_同一行文本怎样分别变成内核设置和init输入

**讲解层次：实现层，Linux 的参数分派与留存。** 内核得到的仍是一串字符，字符本身不会启用驱动。内核根据空白、等号和引号切出参数，按名称找到已登记的处理路径。部分设置必须很早生效，使用早期参数入口；其他设置在普通或相应初始化阶段处理。解析可能在缓冲区插入字符串结束符，因此内核维护解析副本，同时保留供日志与 `/proc/cmdline` 使用的命令行文本。

`earlycon` 请求早期控制台，`console=` 选择普通控制台，二者依赖的初始化时机不同；只设置后者不能保证在普通控制台驱动就绪以前看到输出。`root=` 告诉根文件系统准备路径去哪里寻找根，`rootwait` 影响等待策略；若所需存储驱动没有编入合适阶段，文本正确也不能让设备立即出现。有 initramfs 时，其中的初始化程序还可能参与解释根文件系统选择，实际挂载者也要一起定位。

再看一个专门用于分类的文本样本，它不是任何板卡的推荐启动参数：

```text
console=ttyS0,115200 root=/dev/mmcblk0p2 rootwait labflag=A driver.opt=1 rescue -- init_note=B
```

先固定 `labflag`、`rescue` 没有被本内核登记处理，`driver.opt` 只是模块参数形态的示意名。普通分派会先检查已登记参数与旧式设置处理器；剩下的未知项目才进入下表的去向。

| 文本项 | 在给定前提下的去向 | 可据此推出什么 |
| --- | --- | --- |
| `console=...`、`root=...`、`rootwait` | 对应已编入的内核参数处理路径 | 处理函数接到请求，仍要核对驱动和设备是否成立 |
| 未被识别的 `labflag=A`，名称不含点 | 放入交给第一个用户态初始化程序的环境项 | 这是内核从命令行构造的进程环境，不是共享 U-Boot 环境表 |
| 未被识别的 `rescue`，无等号且名称不含点 | 放入初始化程序的参数列表 | 含义由该程序决定，内核不保证它表示某种恢复模式 |
| `driver.opt=1` | 名称含点，按模块参数等规则另行处理，不作为普通未知项送 init | 实际模块与参数必须存在；内建和可加载模块的消费时点不同 |
| `--` 后的 `init_note=B` | 作为初始化程序的 **命令行实参** | 即使有等号也不因此成为环境项，程序可以自行再解释 |

模块参数带 `模块名.参数名` 前缀时，内建模块可在内核初始化中处理；可加载模块还取决于加载工具怎样读取 `/proc/cmdline`、构造加载参数及模块是否实际加载。看到带点的名字不表示某个模块已经接受它。[内核参数文档的总则](https://docs.kernel.org/6.12/admin-guide/kernel-parameters.html) 给出未知项与 `--` 的分界；固定版的缓冲区、配置和分派实现从上面的源码模块进入。

这里又出现了一个名为“环境”的对象：Linux 执行第一个用户态程序时传入的环境数组。它属于新进程的启动接口，由内核选出的字符串构成。原来的 U-Boot 中设置 `board_note=A` 并不会自动产生这个数组项；必须先由固件把文本传入内核命令行，再满足相应分派规则。以后登录 Shell 的环境是否保留它，还取决于 init、服务管理器和登录程序，不能从启动参数直接推出所有进程都能读到它。源码中 [命令行副本](../../research/source_reading/boot_parameters/source_explanations/P01_Linux启动参数接收与分派实现.md#1.5_setup_command_line为什么保留两个副本)、[早期与普通分派](../../research/source_reading/boot_parameters/source_explanations/P01_Linux启动参数接收与分派实现.md#1.6_early参数与参数表怎样分时消费) 和 [未知项与双横线](../../research/source_reading/boot_parameters/source_explanations/P01_Linux启动参数接收与分派实现.md#1.7_未知参数和双横线怎样改变init输入) 分别解释这些边界。

## 19.5\_把没有生效的问题定位到具体交接边界

现在用同一条链检查真实板。目标是在 **已经能够启动的已知配置** 上观察现有文本，随后只改变一个条件。先保留本板原来的控制台、根文件系统和装载地址，不把本章教学设备名覆盖到真实配置，也不需要为了观察而执行 `saveenv`。

在目标板的 U-Boot 提示符中，先查看当前环境：

```text
env print bootcmd bootargs kernel_addr_r fdt_addr_r
```

`env print` 的输出证明当前表中的值，缺少某个名称不表示板一定配置错误：有些板从 FIT 或其他脚本选取输入。继续沿 `bootcmd` 中实际执行的脚本，找到 **最后一次构造 `bootargs`** 的位置。例如某个命令先设置参数再调用另一个脚本，后者可能再次覆盖；修改最早的值并不能证明准备阶段会读到它。

若已经确认本次原始 DTB 被装入 `fdt_addr_r` 指定的可访问范围，并且构建支持 `fdt` 命令，可在 U-Boot 提示符中选择这份工作树并只读打印：

```text
fdt addr ${fdt_addr_r}
fdt print /chosen bootargs
```

`fdt addr` 改变的是后续 `fdt` 命令的工作对象，`fdt print` 展示该树此时的属性。它们不负责加载文件；不能对未加载或未经核对的地址执行。更关键的是，这个观察通常发生在 `bootm`/`booti` 的 M3 修订以前，所以旧值或缺失属性都不能直接证明最终交接错误。要观测最终值，需在自己版本的参数修订完成处增加诊断或使用调试器，并同时记录最终 `images.ft_addr`；不要默认原加载地址仍是最终地址。

若要做一次受控改值，先固定更窄的实验条件：已验证能启动的 ARM64 `Image` 与 DTB 已分别加载到 `kernel_addr_r`、`fdt_addr_r`，不使用外置 initrd，当前 `bootargs` 已包含本板完整启动参数且不含 `--`，并启用了 Hush 命令解析器。选择没有被板级脚本使用的标记名；以下 `labflag` 只是观察标记，按上一节规则可能传给 init。先记录 `env print bootargs` 的原输出，在已完成最后一次参数构造后执行：

```text
env set bootargs "${bootargs} labflag=A"
env print bootargs
```

在 Hush 中，`${bootargs}` 此刻展开为当前值，双引号让组合结果成为一个参数；`env set` 把追加后的完整文本写回当前环境。第二条应显示原参数仍在、末尾多了 `labflag=A`。不要反复追加，也不要再执行会重建参数的上层 `bootcmd`。确认仍满足刚才的镜像条件后，直接执行原路线的最终交接命令：

```text
booti ${kernel_addr_r} - ${fdt_addr_r}
```

这条命令只适用于刚才限定的路线：第一项给已有 Image 地址，`-` 表示不提供外置 initrd，第三项给已有 DTB 地址。使用 FIT、外置 initrd 或 ARM32 的板继续沿自己已验证的最后命令，不能替换为这条。若板钩子没有覆盖文本、内核没有强制内置命令行，Linux 中应能看到追加标记。整个过程没有 `saveenv`；需要恢复时，在仍可正常交互的 U-Boot 中用记录的原文本重设 `bootargs`。若已进入 Linux，则下次正常加载原持久环境会回到原值，前提是启动脚本没有自动保存；已经清理设备后失败的路径按上一章处理，不强行继续交互操作。

完成启动进入 Linux 后，在该目标系统的 Shell 中读取内核留存文本：

```sh
# 位置：已经启动的目标 Linux Shell，/proc 已挂载。
cat /proc/cmdline
```

`/proc/cmdline` 证明本次运行内核留下了什么文本，不证明每项都已被识别或生效，也不是重读 Flash 中的 U-Boot 环境。若内核和系统提供了设备树的 sysfs 导出，可以再查看其中的原始字符串属性：

```sh
# 位置：同一目标 Linux Shell，sysfs 已挂载且导出 /chosen/bootargs。
tr -d '\000' < /sys/firmware/devicetree/base/chosen/bootargs
printf '\n'
```

`tr` 去掉属性末尾的 NUL 以便显示，`printf` 只补显示换行。文件不存在时先核对是否走 DT 启动、属性是否存在及内核是否导出该接口，不能据此断言“没有启动参数”。该文件反映当前导出的设备树属性；若存在运行时修改也需考虑，因此仍要结合早期接收证据。

两处文本不同，可以按 `CONFIG_CMDLINE` 的架构策略及命令行长度限制继续查。在启用 bootconfig 的场景，还可能有附加命令行进入内核留存文本；不要把差异一律归咎于固件。两处文本相同而行为不符，则把调查移到参数处理函数、驱动配置和实际运行对象，而不是重复保存环境。

| 已观察到的现象 | 优先核对的边界 | 为什么先查这里 |
| --- | --- | --- |
| 手工设置后，进入启动命令前又变回旧值 | 脚本的最后写入者 | 复制尚未发生，问题已在当前环境中出现 |
| 删除变量后 Linux 仍有旧参数 | DTB 原属性、板钩子、内核内置值 | 缺值不会必然清属性，接收方也有默认来源 |
| 原始 DTB 看起来正确，内核文本却不同 | 最终 DTB 指针及后续修订，再查内核组合策略 | 观察的可能是交接前旧副本 |
| 本次有效，复位后丢失 | 持久后端选择、保存结果与下次导入 | 这是跨启动生命周期，才需要考虑持久化 |
| `/proc/cmdline` 有新项，设备行为没变 | 参数是否登记、配置是否编入、目标驱动何时消费 | 收到文本与完成动作是不同证据 |
| 最后固件打印后无任何输出 | 入口合同、DTB有效性、earlycon与普通控制台 | 尚未证明内核已走到可观察点，不能先归因于 bootargs |

最后做两个迁移判断。其一，在 U-Boot 里只执行 `env set labflag A`，随后沿原样脚本启动，Linux 的 `/proc/cmdline` 会自动增加 `labflag=A` 吗？其二，内核启用 `CONFIG_CMDLINE_FORCE`，手工改 `bootargs` 后再执行 `saveenv`，能否使内核改用这段文本？

第一题需要找到显式消费者；没有脚本或钩子把它组合进启动参数，就不会增加。第二题的覆盖发生在接收侧，保存固件环境不能改变内核已编入的选择策略。两题都要求先找到谁读哪一份状态，再判断该改哪一端。

至此可以沿“当前环境 → 最终 DTB → 入口寄存器 → 内核缓冲区 → 参数处理者”追查一项设置。U-Boot 专题的交接在接收方已能解释参数时闭合；后面的工作由内核建立内存管理、调度、驱动与用户空间。继续阅读 [内核引导与初始化](../../publications/books/running_linux_kernel/P03_内核引导和初始化.md)，或从 [Kernel 正文入口](../kernel/大纲.md) 选择其中一个机制。根文件系统能否挂载、首个用户进程能否运行，还需要这些机制自己的运行证据。

---

上一篇：[内存镜像如何变成Linux入口现场](P18_内存镜像如何变成Linux入口现场.md)

专题导航：[阅读地图](大纲.md#1.1_从可执行条件走到完整命令周期)
