---
id: knowledge.system_software.linker.elf_map_addresses
title: "从ELF与map区分三个地址"
kind: engineering
status: evolving
domains:
  - linux
  - system
---

# 第3章\_从ELF与map区分三个地址

上一章写下了“代码留在 FLASH、可写对象放到 RAM”的布局。现在最容易误判的是拿工具输出中的某个十六进制数，直接当成烧录偏移或 CPU 访问地址。本章继续使用上一章的临时实验目录和三份材料，先实际构建，再让三种坐标各自回答一个问题：对象在哪里运行，初值被安排从哪里装载，文件字节保存在哪里。

## 3.1\_让\_ELF\_map\_和二进制分别回答一个问题

布局写完还只是设想。下面按 **编译 → 链接 → 核对地址 → 导出字节** 的顺序检验，同一工作目录保留所有中间产物，出现错误时不需要猜测旧文件来自哪次构建。

```bash
# 工作目录：第 2 章创建的 linker-lab 临时目录，含 entry.S、image.c、image.lds。
arm-none-eabi-gcc -mcpu=cortex-a9 -marm -c entry.S -o entry.o
arm-none-eabi-gcc -mcpu=cortex-a9 -marm -std=c11 -O1 \
  -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-common \
  -ffunction-sections -fdata-sections \
  -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -c image.c -o image.o
```

第一条产生入口目标文件。第二条声明独立运行环境，禁止隐式使用普通库函数，并把函数和数据拆成细粒度节；本实验不使用异常展开，所以关闭相应表生成。`-c` 到目标文件就停止，还没有安排最终地址。

```bash
# 工作目录：第 2 章创建的 linker-lab 临时目录。
arm-none-eabi-ld -T image.lds --gc-sections -Map=image.map \
  entry.o image.o -o image.elf
arm-none-eabi-objdump -h image.elf
arm-none-eabi-nm -n image.elf
```

`-T` 指定脚本，`--gc-sections` 开启未使用输入节的回收，`-Map` 保存归属报告。`objdump -h` 同时给出节的 VMA、LMA 和 ELF 文件偏移；`nm -n` 按地址排列符号。下面同时看 `objdump` 的标志：`ALLOC` 表示为节分配运行空间，`CONTENTS` 表示节有实际内容，`LOAD` 表示属于装载内容。这些是工具输出的属性名，不是额外内存块。上述版本的关键结果如下，省略非装载属性节：

| 输出节 | 大小 | VMA | LMA | ELF 文件偏移 | 本次作用 |
| --- | --- | --- | --- | --- | --- |
| `.text` | `0x9c` | `0x08000000` | `0x08000000` | `0x10000` | 入口与初始化代码 |
| `.rodata` | `0x8` | `0x0800009c` | `0x0800009c` | `0x1009c` | `scale` |
| `.registry` | `0x8` | `0x080000a4` | `0x080000a4` | `0x100a4` | 两个保留的表项 |
| `.data` | `0x4` | `0x20000000` | `0x080000ac` | `0x20000` | `bias` 的 RAM 地址与镜像初值 |
| `.bss` | `0x4` | `0x20000004` | 工具显示 `0x080000b0` | `0x20004` | 只有 ALLOC，无 CONTENTS/LOAD |
| `.stack` | `0x400` | `0x20000008` | 工具显示 `0x080000b0` | `0x20008` | 只有 ALLOC，无 CONTENTS/LOAD |

最后两行工具显示的 LMA 不表示镜像里真的保存了 BSS 和栈的内容。必须连同 CONTENTS、LOAD 等标志判断。`.data` 在 ELF 内的偏移是 `0x20000`，在目标地址图中的 LMA 却是 `0x080000ac`；两个数描述不同坐标。

```bash
# 工作目录：第 2 章创建的 linker-lab 临时目录。
arm-none-eabi-readelf -h -S -l image.elf
arm-none-eabi-objcopy -O binary image.elf image.bin
wc -c image.bin
arm-none-eabi-objdump -s -j .registry image.elf
```

`readelf -h` 看入口，`-S` 看节表，`-l` 看加载段及节到段的对应；单独 `-S` 不能替代 LMA 检查。`objcopy` 去掉 ELF 管理结构，按可导出节的装载布局生成原始字节。本例 `image.bin` 是 **176 字节，即 `0xb0`**，不是 ELF 的文件长度，也不包含 RAM 的 1 KiB 栈。最后一条看到先 `11111111`、后 `22222222`，稍后会解释为什么顺序与声明顺序相反。

若代码大小变化，重新从取得装载地址的表达式 `LOADADDR(.data)` 与取得节大小的表达式 `SIZEOF(.data)` 计算镜像末端，不照抄 `0xac`。从裸文件开头到 `.data` 初值的位置，在本实验是 `LMA(.data) - 0x08000000`；换成有引导头、签名或多组件封装的文件时，这个公式未必还能直接用于存储偏移。

## 3.2\_从一个变量反查输入节和输出位置

上面的表告诉我们 `bias` 最终在 RAM 起点，却还没告诉我们是哪个输入带来了它。**映射文件（map file）** 是链接器对本次决策的记录，不参与目标执行。打开当前实验目录里的 `image.map`，或者只筛出有关行：

```bash
# 工作目录：第 2 章创建、刚刚完成链接的 linker-lab 临时目录。
grep -n -E 'Discarded input|\.data|bias|unused_helper' image.map
arm-none-eabi-objdump -s -j .data image.elf
```

在 map 的内存布局部分，先找输出节 `.data` 的起点、大小和 load address，再看它下面缩进的输入节与 `image.o`，最后看 `bias` 符号。这样按“输出范围 → 输入所有者 → 符号”反查，能区分脚本放错与编译输入就不对。被回收输入节通常列在 map 的另一部分，不要把那里出现的名字当成它仍在最终地址空间里。

`objdump -s -j .data` 只查看该输出节保存的内容。小端目标中十进制 17 的四个字节应为 `11 00 00 00`。把这四个字节与表中的三种坐标放在一起，关系才完整：

- `0x20000000` 是运行代码访问 `bias` 的地址。
- `0x080000ac` 是本次布局为初值给出的装载地址。
- `0x20000` 是那四个字节在 ELF 文件中的位置；导出原始二进制后，它们位于本例文件偏移 `0xac`。

这些坐标可以数值相等，也可以不同；不能以相等作为定义，更不能用某一列替换另两列。

## 3.3\_只移动\_RAM\_起点\_哪些数值应当跟着变

现在用一个受控变体检验上述解释。仅把 RAM 起点从 `0x20000000` 改到 `0x20000100`，FLASH、源码、输入对象和区域容量保持不变：

```bash
# 工作目录：保留正常 image.elf/image.bin 的 linker-lab 临时目录。
sed 's/ORIGIN = 0x20000000/ORIGIN = 0x20000100/' image.lds > moved_ram.lds
arm-none-eabi-ld -T moved_ram.lds --gc-sections -Map=moved_ram.map \
  entry.o image.o -o moved_ram.elf
arm-none-eabi-objdump -h moved_ram.elf
arm-none-eabi-nm -n moved_ram.elf
arm-none-eabi-objcopy -O binary moved_ram.elf moved_ram.bin
wc -c image.bin moved_ram.bin
```

先预测再看输出：`bias` 与数据边界应一起增加 `0x100`；`.data` 初值的 FLASH 装载地址没有必要因此移动，镜像长度也没有必要增加 `0x100`。本章工具版本的结果正是 `.data` VMA 变为 `0x20000100`，LMA 仍为 `0x080000ac`，两个裸镜像都为 176 字节。ELF 的文件偏移由链接器的文件布局和对齐决定，应重新查看，不能凭 RAM 偏移机械推算。

这两个裸镜像也不必逐字节相同：引用 RAM 地址的机器码或地址常量可能已经被重新定位。**文件长度相同** 与 **内容相同** 是不同命题。实际开发板是否存在这块新 RAM，本实验没有验证；原 `image.lds` 和正常产物没有改动，继续后续章节时仍使用原布局。

## 3.4\_节与加载段怎样描述同一份文件

**节（section）** 让链接器和分析工具按用途组织内容；**段（segment）** 是 ELF 程序头描述的加载或其他运行信息范围。一个可加载段可以覆盖多个节，因此“一个节等于一次加载动作”不是通用规则。`readelf -l` 的节到段映射告诉我们这些关系，段的文件大小与内存大小则可以不同。

例如初始化数据需要文件中的初值字节，而零初始化区可以只要求内存空间。在遵守相应 ELF 装载协议的系统中，加载者按程序头处理这些范围；本专题的裸镜像启动却由已写出的 `runtime_start()` 复制与清零。不能看到一个 ELF 字段，就假定某个不读取 ELF 的加载者会执行它。

本章已经证明目标文件被怎样组织成产物，也能解释镜像长度为什么不等于 RAM 占用。剩余缺口在运行时：链接器只导出了地址，启动代码怎样可靠接过它们？下一章沿同一组边界把构建期与运行期接起来。

---

上一篇：[用最小脚本安置代码与数据](P02_用最小脚本安置代码与数据.md#第2章_用最小脚本安置代码与数据)

下一篇：[布局边界怎样交给启动代码](P04_布局边界怎样交给启动代码.md#第4章_布局边界怎样交给启动代码)

[专题大纲](大纲.md#第1章_Linker_从目标文件到运行布局)
