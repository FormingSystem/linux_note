---
id: labs.uboot.bootargs_transfer
title: "用libfdt观察启动参数的字节复制"
kind: lab
status: evolving
domains:
  - boot
  - embedded
---

# 第1章\_用libfdt观察启动参数的字节复制

材料 [bootargs_copy.c](bootargs_copy.c) 配合 [U-Boot 环境变量怎样成为 Linux 启动参数](../../../../knowledge/uboot/P19_U-Boot环境变量怎样成为Linux启动参数.md#19.2.2_在主机上观察一次真实的DTB属性复制) 使用。正文包含完整程序、取依赖和编译步骤、预期结果与修改练习，本目录不另设一套操作路线。

程序链接 U-Boot v2022.10 固定提交 `4debc57a3da6c3f4d3f89a637e99206f4cea0a96` 中的 libfdt。依赖按上游路径下载到忽略的实验构建目录，不复制为本仓库自有代码。

宿主实验验证真实 DTB 的属性复制、缺失输入保留、空字符串写入和容量失败；教学包装函数仅复现选定分支。它不运行 U-Boot 主循环、板级钩子、Linux 参数解析或目标板，不构成这些路径已运行的证据。
