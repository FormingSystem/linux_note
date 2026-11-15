---
id: research.boot_parameters.navigation.linux_receive
title: "Linux启动参数接收与分派导读"
kind: source
status: evolving
domains:
  - boot
  - linux
  - source_reading
---

# 第1章\_Linux启动参数接收与分派导读

在 U-Boot 中看到 `bootargs` 包含一段文字，还不能证明某个 Linux 驱动已经收到它。中间至少有三次不同的决定：U-Boot 把哪些信息写入交接对象，Linux 选择哪一份命令行，参数解析器把每个词交给谁。本页承接 [启动参数正文](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md)，只追后两次决定。

读完后应能回答一个具体问题：某个值出现在 `/proc/cmdline`，却没有出现在第一个用户进程的环境中，这是否一定是传递失败？答案要从状态位置与消费者推出，而不是把所有带等号的文字都称为环境变量。[总索引](README.md#1.2_版本身份与证据边界) 固定本页的 Linux 6.12.20 来源与验证范围。

## 1.1\_先把传输对象和消费者分开

设备树二进制块 DTB 是 RAM 里的数据对象；入口寄存器携带的是它的物理地址。Linux 映射并验证这个对象后，才从 `/chosen/bootargs` 属性取出字符串。内核没有接收 U-Boot 内存中的环境哈希表，也没有把 U-Boot 所有 `name=value` 逐项导入自己的环境。

读源码时，把下面四类对象分开。它们出现相同文字，是复制和解析的结果，不代表同一个内存地址。

| 对象 | 所在位置与写入者 | 后续读取者 |
| --- | --- | --- |
| DTB 的 `/chosen/bootargs` | 启动前由固件或 U-Boot 准备的 RAM 数据 | Linux 公共 OF 早期扫描 |
| `boot_command_line` | 内核静态数组，由架构接收路径与 OF/ATAGS 解析写入 | early 参数解析、命令行副本建立 |
| `saved_command_line` 与 `static_command_line` | 内核分配的两个独立字符串；前者保留文本，后者允许解析器原地切开 | `/proc/cmdline`、分阶段参数解析 |
| `argv_init` 与 `envp_init` | 内核准备的首个用户程序参数和环境指针数组 | `kernel_execve`，随后才是用户态 init |

这四类对象的地址关系见 [实现页状态图](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.1_状态载体与端到端时序)。`argv` 是程序启动参数列表，`envp` 是它的初始环境列表；二者都属于新程序的输入，但接收和解释规则不同。

## 1.2\_沿六个阶段追踪字节和所有权

这里的 S0～S5 表示一次启动接收的连续阶段，不是某个结构体里的状态枚举。每个阶段只增加下一步确实需要的对象。

| 阶段 | 进入触发与动作 | 状态落点与完成条件 | 下一步问题 |
| --- | --- | --- | --- |
| S0 地址交接 | 引导程序跳入内核；AArch64 用 x0，ARM32 用 r2 | 入口代码把地址保存在内核启动状态中 | 地址有效吗，指向哪种对象？ |
| S1 对象验证 | 架构 `setup_arch` 映射并识别交接对象 | DT 路径建立 `initial_boot_params`；ARM32 还可能选择 ATAGS | 哪些字节是命令行？ |
| S2 字符串选择 | 扫描 chosen 或 ATAG_CMDLINE，应用编译时策略 | `boot_command_line` 得到有界字符串 | 后续切词会不会毁掉观察依据？ |
| S3 保存与切词准备 | `setup_command_line` 建立副本；early 解析可已在架构初始化内执行 | 保留副本与可修改副本分开 | 每个词由哪个表消费？ |
| S4 参数分派 | early、普通参数表、`__setup` 和 initcall 分阶段处理 | 回调修改各自状态；未消费项按规则进入 init 输入 | 用户态究竟收到 argv 还是 envp？ |
| S5 用户态与观察 | `kernel_execve` 启动 init；proc 提供文本查询 | init 取得自身输入，`/proc/cmdline` 提供保留文本 | 文本存在是否等于功能已生效？ |

AArch64 的 S0～S1 在 [ARM64 入口实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.2_ARM64怎样保留并验证DTB地址) 中展开。ARM32 的 r2 既可能指向 DTB，也可能指向传统标签列表 ATAGS，因此先读 [ARM32 选择分支](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.4_ARM32怎样选择DT或ATAGS)，再把 DT 路径接回公共 S2。不能把 ATAGS 当成 ARM64 协议的一个任意替代品。

S2 也是最容易误判的地方。默认策略优先采用非空的 DT bootargs；没有这份字符串时才用内核编译时 `CONFIG_CMDLINE`。`CMDLINE_FORCE` 则强制采用编译时字符串。此版本 ARM64 Kconfig 没有 `CMDLINE_EXTEND` 选择；ARM32 虽有 EXTEND，DT 与 ATAGS 的拼接顺序还不同。具体分支在 [OF 配置实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.3_OF怎样复制bootargs并应用配置) 与 [ARM32 实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.4_ARM32怎样选择DT或ATAGS)，不能用“启动参数总是覆盖内核默认值”代替核对。

## 1.3\_按消费者读参数而不是按外形猜用途

设接收字符串中出现 `root=...`、`ln_note=alpha`、`ln_flag`、`demo.option=1`。单看等号，无法判定其归属：已注册参数先由内核对应回调处理；只有继续落到未知参数处理的文字，才按默认规则分流。这里假定 `ln_note`、`ln_flag` 和 `demo.option` 没有已注册消费者。

| 文字与所在位置 | 本版本普通启动解析中的去向 | 为什么不能混用 |
| --- | --- | --- |
| `root=...` 等已登记名字，位于 `--` 前 | 对应参数表或 `__setup` 处理器 | 值用于内核行为，不自动进入 init 环境 |
| 未登记的 `ln_note=alpha`，位于 `--` 前 | `envp_init` | 这是由命令行重新构造的用户进程环境项 |
| 未登记的 `ln_flag`，位于 `--` 前 | `argv_init` | 无等号，作为程序参数 |
| 未消费且名字含点的 `demo.option=1` | 不加入 init 的 argv/envp | 保留模块参数场景；可加载模块还需用户态加载工具配合 |
| `-- user_mode=lab` | 正常无前序解析错误时，`user_mode=lab` 加入 `argv_init` | 分隔符改变归属；等号没有把它改成环境项 |

特殊的 sysctl 别名、early 参数与 `__setup` 检查发生在这张表的“未登记”判定之前。early 参数的处理时机也不同：AArch64 和 ARM32 的 `setup_arch` 会先调用 early 解析，公共启动代码稍后再调用时由一次性标志避免重复。这些阶段与注册表的关系见 [分时消费实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.6_early参数与参数表怎样分时消费)，未知项与 `--` 的准确控制流见 [init 输入实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.7_未知参数和双横线怎样改变init输入)。

参数名重复时也不能统一套用“后者获胜”。解析器负责按顺序递交，某个回调可以覆盖旧值、累积列表、只接受第一次或拒绝输入；判断最终行为必须继续读那个参数的消费者。本模块到完成分派为止，不替每个驱动承诺效果。

## 1.4\_用观察点定位变化发生在哪一段

诊断时先问“我正在观察哪个对象”，再比较值。U-Boot 命令行最后打印的环境 `bootargs`，最终 DT 属性，Linux 保存的命令行，以及 PID 1 的环境是四个不同观察点。任何两点不一致都应沿 S0～S5 定位，不能直接归因于 UART、驱动或文件损坏。

在已启动的目标 Linux 上，可以只读比较 DT 属性与命令行：

```sh
# 执行位置：采用设备树启动且已挂载 sysfs/proc 的目标 Linux。
tr -d '\000' < /sys/firmware/devicetree/base/chosen/bootargs
printf '\n'
cat /proc/cmdline
```

第一行把 DT 属性结尾的 NUL 字节从显示中去掉，不修改属性；第二行只补显示换行。第三行读取内核保留字符串。DT 文件不存在可能表示该属性没有提供、接口不可用或走了其他启动路径，不能把“文件不存在”简化成“内核没收到任何参数”。`/proc/cmdline` 不存在还需检查 proc 是否挂载及 `CONFIG_PROC_FS`。

两份文本不同时，先检查 `CMDLINE_FORCE` 等配置以及 bootconfig 补充输入；相同时，也只证明文本保留一致，不证明全部参数已消费。`/proc/cmdline` 的生成位置和边界见 [保存文本实现](../source_explanations/P01_Linux启动参数接收与分派实现.md#1.8_proc_cmdline展示保存文本而非消费结果)。PID 1 或后代 shell 还可能清理环境，因此后代 shell 的 `env` 不是交接瞬间 `envp_init` 的完整记录。

本页命令是供目标环境复查的步骤，本轮没有执行目标启动实验。已有证据足以解释接收与分派规则，不能替代对部署镜像、实际 DTB 和 init 行为的观测。
