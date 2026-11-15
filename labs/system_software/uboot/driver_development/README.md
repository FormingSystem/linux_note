---
id: labs.uboot.driver_development
title: "U-Boot真实驱动构建与探测实验材料"
kind: lab
status: evolving
domains:
  - boot
  - build
  - driver
---

# 第1章\_U-Boot真实驱动构建与探测实验材料

连续讲解、完整代码、构建命令及失败对照见 [开发实训正文](../../../../knowledge/uboot/P14_从最小驱动改动走到可验证的构建产物.md)。本目录提供可直接复制到独立上游 U-Boot v2022.10 工作副本的材料，不是另一份 U-Boot 源码树。

| 材料 | 独立工作副本中的用途 |
| --- | --- |
| `note_counter_driver.c` | 复制为 `drivers/misc/note_counter.c`，注册纯软件教学驱动 |
| `note_counter_command.c` | 复制为 `cmd/note_counter.c`，提供 `status` 与 `read` 子命令 |
| `note_counter.dtsi` | 加入 sandbox 控制设备树，描述一个实例及初值 |
| `Kconfig.driver`、`Kconfig.command` | 分别追加到两个所属目录的 Kconfig，独立选择驱动与命令 |
| `Makefile.driver`、`Makefile.command` | 分别追加到两个所属目录的 Makefile，选择各自对象 |

目标源码固定为官方 U-Boot 提交 `4debc57a3da6c3f4d3f89a637e99206f4cea0a96`。教学 C 文件采用仓库偏好的 4 空格格式；Kconfig/Make recipe 语法仍遵守各自工具要求。`linux-note,note-counter` 只是教学匹配串，不是已经提交上游的硬件 binding。

本实验需要 Linux 宿主运行真实 sandbox U-Boot。宿主 API 替身、单独编译几个结构体和 Windows MinGW 程序都不能替代本实验的完整构建与运行。已验证环境、运行对照与硬件边界见正文的 [分层验证范围](../../../../knowledge/uboot/P14_从最小驱动改动走到可验证的构建产物.md#14.9_把实验经验带回真实板时还缺什么)。
