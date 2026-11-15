---
id: atlas.roadmaps.linux_textbook_refactor
title: "Linux 教材重构蓝图与批次记录"
kind: track
status: evolving
domains:
  - navigation
  - linux
---

# 第1章\_Linux教材重构蓝图与批次记录

本轮目标是把 Linux 材料组织成可以连续学习的原创教材：借鉴《C Primer Plus》《C++ Primer Plus》循序渐进、实例带动、耐心解释和渐进练习的教学方式，不复制原书表达或目录。本文保存作者的工作型蓝图和批次结果；读者从 [Linux 内核机制学习路线](../tracks/linux_kernel_track.md)开始，人工评审结论仍只在 [评审地图](../maps/knowledge_review_map.md)维护。

## 1.1\_范围与基线

本页的历史基线编号标识重排前的提交，后续进度和状态仍按记录时点解释，不改写为今天的提交。旧基线应从维护者保存的完整归档读取；恢复方法见 [重排前提交的归档入口](../../governance/conventions/git_guide.md#1.7.1_重排前提交怎样从归档读取)，新克隆的主线不保证包含这些旧对象。

2026-10-16，教材历史恢复后，开发者明确将本轮范围确认为 **全仓现有说明文档**，要求采用补全后的 skill 持续重构至完成。本轮独立盘点以提交 `393e2e5f02e0794f81bacd5d954865cdbd245fed` 为起点，并继续纳入新增与拆分文档；任务按连续执行方式推进，未建立定时任务。历史恢复过程见[恢复与 GIC 修订记录](../../governance/migration/repository_textbook_refactor.md#1.1.1_20261016历史恢复与GIC修订)，本轮收尾范围、验证和交付边界见[全仓复审收尾](../../governance/migration/repository_textbook_refactor.md#1.1.4_20261018全仓复审收尾)。

本页保留学习依赖和旧批次摘要；**当前逐篇状态只看清单的 `current_pass`**，当前工作与验证见[重构记录](../../governance/migration/repository_textbook_refactor.md#1.1_范围与恢复入口)。下文旧批次的 `validated`、剩余数量和“下一项”仅描述当时进度，不是当前续接指令，更不能替代本轮完整冷读与改写。

**2026-09-25 质量结论更正：此前批次中的“完成”、`validated` 与“剩余328项”保留为历史工作记录，暂停作为教材质量完成度使用。** 开发者指出class_sysfs的卡片化问题后，跨批次抽查又发现Maple游标的字段/状态集中引入、Lockdep成本章的工具与核对清单堆叠等讲解断点。全量清单现增加独立的质量复审要求，覆盖全部条目并按文档职责判断；已通过的源码和技术验证保留，不能代替可学性验收。先修复class_sysfs，再回查此前已标完成批次。尚未逐篇复核，不能给出新的教材完成百分比或把全部旧文一概判坏。

2026-09-21 盘点，Git 起点为 `d2a942520db0b5dd0ab9d8e71225119e1bbf5042`。计数包含大纲、参考页和正文，不等于已完成的教材章数：`knowledge/kernel/` 207 篇、`knowledge/kernel/subsystems/` 27 篇、`knowledge/kernel/drivers/` 48 篇，共 282 篇 Linux 主体材料。另有 `knowledge/system_software/` 18 篇作为系统构建扩展，`knowledge/foundations/` 28 篇按实际先修依赖审查。不能把“全部 Linux”缩成只处理名字叫 linux 的一个目录，也不因此改写无关基础知识。

2026-09-21 开始的批次采用 **rewrite**：用户先选定基础入口与阅读路线作为首批，随后授权全仓按同一标准持续推进。上面的统计保留初始 Linux 范围；当时的全仓范围与逐项进度保存在[逐文件工作清单](../../governance/migration/textbook_refactor_inventory.json)，后续批次无须逐批等待确认是该轮授权记录。未实际处理的正文不标为已重构。已有人工批注、事实边界和有效知识点先盘点再处理。路径和稳定 ID 没有实际重组需要时保留，避免把改名数量当作进度。

源码研究、平台记录、实验和出版编排在全仓范围中分别按证据、平台边界、可复现过程和阅读组织的职责审查；不把它们全部套成同一种教材，也不把稳定正文与版本化导读改成镜像，不回写历史刊物。当前 Codex skill 以 [ai_agent_skill 独立仓库](https://github.com/FormingSystem/ai_agent_skill) 中的版本为权威来源，本机安装目录是镜像；同步关系见 [AGENTS.md](../../AGENTS.md#1.12_Codex_skill_外部仓库协作)。下文各批“主源同步”的描述保留当时事实，不定义当前同步方向。

## 1.2\_全量阅读依赖与批次

下表保留按认识依赖组织的工作分组。范围中的篇数是初始盘点规模，后续拆分会改变文档数；本表不重复维护执行状态。表内入口指向真实材料，具体章节顺序由对应大纲维护。

| 批次与范围 | 读者带入的认识 | 本批需要获得的能力 | 现有阅读入口 |
| --- | --- | --- | --- |
| B01 基础入口：architecture 中的概貌、源码树及 Atlas 路线 | 能读变量、函数、数组与循环；尚不认识内核对象 | 从读文件区分应用、内核、硬件；按问题找源码，区分源文件与产物 | [内核概貌](../../knowledge/kernel/architecture/kernel_composition/linux内核概貌.md)、[源码树](../../knowledge/kernel/architecture/source_tree/Linux_kernel_目录结构说明.md) |
| B02 模块与设备节点：architecture 其余 3 篇、error_handling 初始 2 篇、驱动 fundamentals 与 misc | 用户与内核边界、源码身份 | 区分装入代码、注册服务和建立访问入口；能恢复一个失败的最小模块实验 | [模块与设备节点](../../knowledge/kernel/architecture/modules_and_device_nodes)、[错误处理](../../knowledge/kernel/error_handling)、[驱动基础](../../knowledge/kernel/drivers/fundamentals) |
| B03 对象组织：data_structures 33 篇 | C 指针、对象与资源 | 从查找和更新需求选择链表、哈希表或树，解释节点与容器关系 | [数据结构](../../knowledge/kernel/data_structures) |
| B04 生命周期：object_lifetime 初始20篇 | 能辨别对象、入口和使用者 | 解释引用何时取得、由谁放弃、什么时候可销毁 | [对象生命周期](../../knowledge/kernel/object_lifetime) |
| B05 并发与事件：synchronization_and_asynchrony 125 篇 | 单个操作及对象生命期 | 从两条交错路径推出同步、等待、通知、延迟执行与回收；以具体状态完成证明 | [同步与异步总纲](../../knowledge/kernel/synchronization_and_asynchrony/大纲.md) |
| B06 文件与观测：io_model 5 篇、kernel_subsystems/vfs 与 tracing | 读文件主线、等待与对象持有 | 串起路径、打开实例、数据、阻塞、缓存及日志证据 | [VFS](../../knowledge/kernel/subsystems/vfs/大纲.md)、[I/O 模型](../../knowledge/kernel/io_model)、[观测](../../knowledge/kernel/subsystems/tracing) |
| B07 设备与驱动：device_model 17 篇，driver_model 中 character_device、device_tree、gpio、gpio_consumers、input、platform_bus | 内核公共机制、文件入口 | 区分硬件描述、注册、匹配、请求处理和拆除，完成一个有恢复路径的设备实例 | [设备模型](../../knowledge/kernel/device_model/大纲.md)、[驱动路线](../tracks/linux_driver_track.md) |
| B08 系统构建扩展：system_software 18 篇及实际依赖的工程、平台记录 | 代码、配置、产物和运行系统的区别 | 解释引导程序、内核、根文件系统怎样接力，并能判断运行物是否来自预期构建 | [系统软件](../../knowledge/system_software)、[系统地图](../maps/linux_system_map.md#1.5_系统启动与构建) |

```mermaid
flowchart LR
    a[读文件的可见结果] -->|建立应用与内核边界| b[源码与模块]
    b -->|识别对象和持有者| c[数据结构与生命周期]
    c -->|加入第二个执行者| d[并发与事件]
    d -->|解释等待和回收| e[文件与观测]
    e -->|把公共机制接到硬件| f[设备与驱动]
    b -->|追踪配置和构建产物| g[系统构建]
    f -->|结合目标平台验证| g
```

这是一条教材主线，不禁止按问题选读。中断上下文、内存顺序、锁、等待、RCU 和检查器有交叉依赖，B05 必须先建立正常执行、可睡眠条件和基本同步，再展开变体；不能把整批压成一章。

## 1.3\_共同写法与质量基准

教学代码与配套验证优先 C/C++，非必要不用 Python。C01a 已将六个既有整数、容器和发布模型改为五份 C11 程序及一份 C++17 程序；C01b 将设备与文件观察改为七份 C11 程序及一份 C++17 程序，完成此前十六项退回材料的适用检查。C01b 已编译 ARM 用户空间对象，未进行目标链接和运行；具体未通过的宿主链接解析观察及其边界保留在工作记录。历史检查记录保留，当前状态以逐文件清单为准。

每批先写出读者已经能解释什么、目前会怎样预测、本章要改变哪个认识。选一个足够小的贯穿任务，先得到一个可见结果，再改变一个条件。正文就地解释代码、输入、返回值和失败原因；旁支在需要时进入，避免先列完整分类再要求读者理解。

章末回顾应回答本章问题，练习按“预测 → 小修改 → 排错 → 迁移”选择合适梯度。答案给出判断过程与边界，不能只贴标准代码。参考页仍以查询为主，不要求每个条目编故事。规则和校准方法统一使用 [讲解写法与读者理解验收](https://github.com/FormingSystem/ai_agent_skill/blob/main/skills/build-linux-note-topic/references/explanation-quality.md)。

读者入口按职责维护：首页提供开始位置，Atlas提供领域入口和先修顺序，专题大纲维护全部已落地章节，工作记录保存逐批完成史。后续批次不能把每次交付的新链接不断追加到同一个首页句子、索引单元格或其他章节段落；应更新对应阅读阶段或场景表，并确认完整章节仍可达。

每批完成条件是正文已经兑现章节契约、示例经过适用验证、入口同步且局限如实记录。作者自查不等于真实读者试读；自动检查也不能升级人工评审状态。

## 1.4\_首批章节契约与内容去向

| 章节 | 贯穿任务与新增认识 | 原材料的处理 |
| --- | --- | --- |
| 内核概貌 | 读取一份文本，区分程序、进程、库函数、系统调用、文件状态、缓存及硬件；改变输入后预测结果 | 保留硬件、架构差异、进程、内存、文件系统、权限、挂载、驱动、模块等主题；按因果重新组织，纠正架构优劣泛化、实时性保证、所有文件操作都需 fd 等过度结论；原架构图保留为辅助视图 |
| 源码目录 | 由读文件问题定位文件处理、内存与硬件目录；判断缺少产物是否表示源码不完整 | 原 37 个条目按源码职责、配置构建、生成产物、版本管理归类；纠正 usr、firmware、git、调度目录和块层文件等错误，保留原 RCU 启动链深读入口并补总索引 |
| 内核路线与入口 | 明确第一篇从哪里读、两章之后能做什么、哪些材料只用于深化 | 保留原各专题入口与版本源码链接；把名词列表转为带问题、先修和退出条件的路线，避免暗示后续旧章已按新标准改完 |

术语顺序：程序 → 正在运行的进程 → 用户态与内核态 → 库函数与系统调用 → 路径与打开状态 → 缓存与设备 → 源文件与构建产物。源码追踪止于当前章节所需的目录、身份及契约，不提前展开 RCU 或文件系统内部算法。

## 1.5\_批次结果与续接点

以下按原批次顺序保存历史结果，便于追查某条推导、拆分和验证从何处进入教材。每段末尾的续接安排仅属于该记录时点；当前任务按 1.1 所述 `current_pass` 推进，不回退到这些旧待办。未运行目标实验的限制仍有效，除非后续记录提供了对应环境与实际结果。

B01 的两篇正文与阅读路线已重写。概貌从短文本读取进入应用、内核与设备的边界；源码树从同一次读取的问题进入目录定位。两章均包含预测、操作、解释、练习和解答。保留原文件路径与稳定 ID，已同步首页、Atlas 导航、系统地图、内容索引及评审地图的显示名称；原有出版物与 RCU 入链仍有效，无需为不变路径改写调用方。没有改写出版快照，也没有改变人工评审结论。

内容统计用于追踪本次 rewrite，不作为质量或内容守恒的替代证明：概貌从 250 行、24 个标题变为 200 行、9 个标题，新增 1 个完整 C 示例和 2 张 Mermaid 图；源码树从 245 行、37 个标题变为 136 行、8 个标题，新增职责与产物表、只读定位实验及 1 张 Mermaid 图。原先按名词反复列点的段落收拢为连续叙述，错误结论按 1.4 中的去向纠正；这不是仅排版任务，不用逐行一致作为验收标准。

本轮验证与边界：

- Codex 主源同步：6 个文件更新、1 个参考文件新增；完成后文件集与规范化内容一致。单向同步工具的 6 项临时仓库测试通过；skill 结构校验通过。
- 教学示例：从正文提取 C 程序，经 Windows MinGW GCC 的 C11 编译及警告检查；短输入、超长输入、空文件、含零字节输入、缺失文件和参数错误共 6 个场景通过。只验证了可移植 C 逻辑，未把它称为 Linux 系统调用跟踪或缓存实测。
- 源码定位：虚拟机恢复后，只读核对本地 NXP 仓库及官方固定提交，定位实验命中预期文件与读取系统调用定义。本地 3 笔实验提交不作为技术分析基线；本地配置不冒充官方发布配置。没有修改外部源码树。
- 两篇正文的连续阅读严格审计通过；4 张 Mermaid 图（含本蓝图）通过仓库所用 Mermaid 11.17.0 解析，未声称经过浏览器视觉验收。
- 概貌术语审计通过。源码树审计保留两项有理由的提示：VFS 是明确前置章已建立且本章回顾的概念，不重复整套定义；LICENSES 是已就地解释用途的目录名称，不是需要编造全称的缩写。其余首次使用问题已经补充或调整。
- 元数据、标题与链接检查通过；MSYS2 中 `format.sh doctor` 发现缺少 `python3`，因此使用本机 Python 直接执行三个仓库脚本内的原始检查程序，而未宣称统一 Bash 入口已通过。skill 目录按仓库约定排除正文标题与元数据格式化，但参与链接检查。
- 通用 `audit_topic.py` 假定目标具有 `大纲.md` 和 `PXX` 文件，不适用于本批保留身份的两篇独立入口；另会把既有忽略目录 `.cache/` 内快照误计为重复 ID。未为通过此检查制造空大纲或改动无关缓存；本批改以真实文件的元数据、标题、链接与连续阅读审计验收。

以上是作者自查与工具验证，尚无真实初学者试读结论。本批不暂存或提交。开发者随后将范围扩展至全仓，逐文件清单与续接入口见[全仓教材重构记录](../../governance/migration/repository_textbook_refactor.md#1.1_范围与恢复入口)。

B02a 已将旧 Makefile 教程重构为[模块构建与部署四章](../../engineering/build/kernel_modules/大纲.md#1.1_四章怎样连起来)，旧入口保留必要机制桥接。已完成检查与未执行的目标实验详见[本批结果](../../governance/migration/repository_textbook_refactor.md#1.4.1_B02a模块构建与部署)。B02 的模块与设备节点正文、字符设备模板仍在推进，其他批次不能因此标记完成。

B02b 已完成[字符设备读写契约](../../knowledge/kernel/drivers/character_device/P05_文件操作契约与数据路径.md)及对应固定版本 I/O 证据，先补齐模板需要的部分复制、记录提交和互斥范围前提；设备号 P02 只修复节点创建路径，尚未完成全章重写。模型验证、源码核对、审计保留项与下一组见[本次续接记录](../../governance/migration/repository_textbook_refactor.md#1.4.2_B02b读写契约与复制进度)。

B02c 已将 P10 的混合模板拆成[有限窗口](../../knowledge/kernel/drivers/character_device/P10_字符设备驱动模板.md)和[P13 环形流](../../knowledge/kernel/drivers/character_device/P13_流式字符设备与等待通知模板.md)，同时重写 P11 的四种入口验证与 P12 分层排错，提供完整材料。ARM 语法、回调边界模型、注册回滚与文档检查的实际范围见[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.3_B02c窗口与环形流模板及运行排错)。尚未执行目标 Kbuild、装卸和并发实验；两份旧模块入口和 P02 仍待完成，不把本批成果等同于 B02 或字符设备全专题完成。

B02d 完成两份旧入口的内容迁移与正文重写，并重写字符设备 P02；新增[模块与设备入口大纲](../../knowledge/kernel/architecture/modules_and_device_nodes/大纲.md#1.1_沿三个问题进入正文)，保留人工批注，以次号解码程序和只读观察衔接服务、路径及多实例身份。内容去向、固定源码核对与验证边界见[本批记录](../../governance/migration/repository_textbook_refactor.md#1.4.4_B02d模块入口与设备身份)。下一组进入错误指针与驱动基础，B02 和全仓仍未完成。

B02e 已把[错误指针专题](../../knowledge/kernel/error_handling/error_pointer/大纲.md#1.1_四次认识变化)重构为返回契约、编码边界、资源回滚与完整观察实验四篇，并保留查询页。纠正 NULL/错误值混用、自动回滚误解及虚构源码，配套固定版本源码导读。源码、宿主模型、ARM 语法检查与未执行目标实验的边界见[本批记录](../../governance/migration/repository_textbook_refactor.md#1.4.5_B02e错误指针与资源失败)。下一组进入驱动框架、kobject 与 misc，随后处理 class 和 file_operations 长文，B02 与全仓仍未完成。

B02f 完成[驱动框架入门](../../knowledge/kernel/drivers/fundamentals/framework_model/大纲.md#1.1_四个问题怎样接起来)：从多实例分离职责，追踪登记与绑定，再用完整 sysfs 属性和 misc 字符模块解释对象、回调及模块寿命。已核对固定源码并完成 ARM 语法、宿主失败路径与文档检查；真实目标装卸尚未执行。内容去向、保留理由和证明边界见[本批记录](../../governance/migration/repository_textbook_refactor.md#1.4.6_B02f驱动框架与两个最小入口)。下一组为 class 与 file_operations 两篇长文；B02 与全仓仍未完成。

B02g 已把原 file_operations 长文重构为[打开、迭代与映射四章](../../knowledge/kernel/drivers/file_operations/大纲.md#1.1_沿对象寿命逐步增加约束)，原路径保留为成员参考，配套三个完整模块、映射用户程序与版本源码说明。ARM 语法、宿主分支、材料一致性和文档检查通过；真实 Linux 运行未执行。原知识去向、源码副本差异修正、保留项及证据边界见[本批记录](../../governance/migration/repository_textbook_refactor.md#1.4.7_B02g文件操作与打开寿命)。下一批为尚未完整冷读的 struct_class；全仓清单仍有待审项，不把本批视为全部完成。

B02h 完整冷读并重构 struct_class 长文，原路径保留[成员参考](../../knowledge/kernel/drivers/fundamentals/kernel_driver_mechanisms/data_strcuture_说明/struct_class.md)，连续正文进入设备模型下的[class 与 sysfs 五篇教材](../../knowledge/kernel/device_model/class_sysfs/大纲.md#1.1_从分类观察到可控数据入口)。两份完整模块分别建立纯属性分类和属性控制读取，固定源码解释发布与活动寿命。ARM、宿主分支及文档验证与未执行目标实验详见[本批记录](../../governance/migration/repository_textbook_refactor.md#1.4.8_B02h分类对象与属性事务)。下一批进入 B03 单链表；其他字符/设备模型正文及全仓仍待逐项审查。

B03a 已完整冷读并重构[链表九章与大纲](../../knowledge/kernel/data_structures/单链表_linked_list/大纲.md#1.1_从一组任务走到容器选择)，以三个任务串起节点、拓扑、并发、发布、失败回滚和容器选择。保留稳定路径、人工批注与评审状态，新增完整材料及版本源码导读。实际验证和局限见[B03a 工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.9_B03a链表拓扑与发布)。下一批为哈希表及 hlist 的版本、算法和接口审查；树专题尚待逐章冷读，B03 与全仓均未完成。

B03b 完成哈希 P01 的完整 C 桶模型与 P03 的固定宽度计算教材，并同步纠正 P06 的 PID 版本事实；后者仍保留待审。源码、模型、导航和验证边界见[B03b 记录](../../governance/migration/repository_textbook_refactor.md#1.4.10_B03b哈希桶与计算契约)。开发者新增 C/C++ 优先要求，已将此前涉及 Python 教学示例的十六项退回待修订，下一批先处理这些实际程序和说明，再继续 hlist。此为新要求下的复核，不抹去历史检查结果，也不把此前验证视为新要求已经满足。

B03c 完成 hlist 入口槽与 RCU 旧路径两章、两份 C 程序及一个完整模块，新增节点模块导读与三份唯一实现讲解。人工批注及有效知识的去向、固定证据、检查结果和未执行目标实验见[B03c 记录](../../governance/migration/repository_textbook_refactor.md#1.4.13_B03c节点入口槽与RCU旧路径)。下一批继续动态容量、子系统应用与综合模块，全仓清单仍有待审项。

B03d 重写动态表 P05，并新增[P08 接口回收实验](../../knowledge/kernel/data_structures/哈希表_Hash_Table/P03_高级进阶与性能调优/P08_rhashtable接口与回收实验.md#8.1_先固定本例的拥有者)。固定源码纠正三类标记混淆和无依据性能承诺，C 模型重放链尾重扫；证据、验证与未执行项见[B03d 记录](../../governance/migration/repository_textbook_refactor.md#1.4.14_B03d动态表迁移与接口回收)。下一批继续子系统应用和综合模块，全仓尚未完成。

B03e 完成 P06 子系统身份比较与 P07 固定桶完整模块：保留近期 PID 版本修正及人工批注，增加 C 完整身份模型、失败回滚与五篇源码导读/实现说明。证据、检查和目标运行限制见[B03e 记录](../../governance/migration/repository_textbook_refactor.md#1.4.15_B03e子系统身份与固定桶完整实验)。下一组进入树结构逐章冷读；全仓尚未完成。

B03f 完整冷读树 P01，保留原有术语、图和表示推导，将存储与实验移入[P16](../../knowledge/kernel/data_structures/红黑树_rb-tree/P16_普通树的表示与构建实验.md#16.7_运行预测与资源回收)，补齐 C 程序的分配失败与回收，原人工状态不变。范围、保留理由与验证见[B03f 记录](../../governance/migration/repository_textbook_refactor.md#1.4.16_B03f树关系与表示实验)。下一批继续 P02 二叉树；未把首章拆分称为全树专题完成。

B03g 完整冷读 P02，并沿[二叉结构、四种遍历与查询路线](../../knowledge/kernel/data_structures/红黑树_rb-tree/大纲.md#1.1_沿问题进入现有章节)拆为 P02/P17～P21，保留二十一张图和手工推演，补齐九份 C/C++ 完整材料的资源、容量和查询边界。内容去向、保留依据、验证与未执行项见[B03g 记录](../../governance/migration/repository_textbook_refactor.md#1.4.17_B03g二叉遍历与查询边界)。下一批进入 P03 搜索树；全仓尚未完成。

B03h 完整冷读 P03，将搜索插入、[删除回接](../../knowledge/kernel/data_structures/红黑树_rb-tree/P22_BST删除与子树回接.md#22.2_从图中的替换走到地址上的回接)与[排序验证](../../knowledge/kernel/data_structures/红黑树_rb-tree/P23_BST验证与高度边界.md#23.6_运行全子树边界反例)组织为三个单元，保留原二十八张图及批注，补齐三份 C/C++ 程序。证据与检查、内容去向和未执行项见[B03h 记录](../../governance/migration/repository_textbook_refactor.md#1.4.18_B03h搜索树插入删除与验证)。下一批从 P04 退化继续；全仓尚未完成。

B03i 完成[P04 退化观察](../../knowledge/kernel/data_structures/红黑树_rb-tree/P04_为什么_BST_会退化.md#4.2.4_用节点访问次数观察退化)，新增完整 C 计数实验，区分相对失衡、维护代价和静态构建边界，保留原图解及人工重点并修正多路家族关系。证据、保留理由与验证见[B03i 记录](../../governance/migration/repository_textbook_refactor.md#1.4.19_B03i退化观察与平衡代价)。下一批进入 P05 旋转，全仓尚未完成。

B03j 完整冷读 P05，先完成[普通单旋与互逆实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P05_旋转的作用与局部重排.md#5.4.11_用根引用运行一对互逆动作)，保留图解及四个 C 示例，补齐根槽、写入依赖、独占前提和 C++ 完整程序。七键全排列检查及未执行项见[B03j 记录](../../governance/migration/repository_textbook_refactor.md#1.4.20_B03j普通左右旋与入口槽)。组合条件、AVL 诊断、Linux 证据与拆章继续推进，P05 仍保留待完成，全仓尚未完成。

B03k 将全部组合单元组织为[P24 形状判断](../../knowledge/kernel/data_structures/红黑树_rb-tree/P24_组合旋转与形状判断.md#24.1_章节内容说明)，保留十一张图和内部例子，纠正形状即失衡的混淆，提供三份完整 C/C++ 材料与双旋拒绝检查。内容去向、验证及边界见[B03k 记录](../../governance/migration/repository_textbook_refactor.md#1.4.21_B03k组合旋转与形状诊断边界)。下一项继续 AVL 高度诊断与实现，P05 和全仓尚未全部完成。

B03l 将诊断与回溯组织为[P25 AVL 更新传播](../../knowledge/kernel/data_structures/红黑树_rb-tree/P25_AVL高度诊断与更新传播.md#25.23_运行完整高度维护程序)，保留原推导并补齐缓存、停止条件、完整 C 程序和多层删除观察。518400 组插删次序、失败回收及其他边界见[B03l 记录](../../governance/migration/repository_textbook_refactor.md#1.4.22_B03lAVL高度诊断与更新传播)。下一项为固定版本 Linux 旋转证据与 P05 收束，全仓仍待继续。

B03m 先完成[P10 查找与旧路径实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P10_Linux_6.12_内核_rbtree_查找与返回边界.md#10.2.10_用完整C程序观察相等节点和旧路径)，建立[固定源码查询入口](../../research/source_reading/rbtree/navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.2_按问题选择源码入口)，并同步 P05/P12 的并发事实。具体保留与纠错、验证及边界见[B03m 记录](../../governance/migration/repository_textbook_refactor.md#1.4.23_B03m查找契约与旧入口路径)。P05、P10、P12 均未标记整章完成，下一项继续插入修复的忠实源码与唯一展开；全仓继续。

B03n 修订 P10 的红叶接入与插入修复，补齐完整私有内核模块，并恢复固定上游语句与共享父槽的唯一实现。范围、C 算法验证及目标未运行边界见[B03n 记录](../../governance/migration/repository_textbook_refactor.md#1.4.24_B03n插入修复与父槽交接)。下一项先将查询与插入完整组织为两个阅读单元，再继续删除、后继、替换与 P05 收束；P10 仍 pending，全仓尚未完成。

B03o 将已修订内容完整组织为[P10 查询](../../knowledge/kernel/data_structures/红黑树_rb-tree/P10_Linux_6.12_内核_rbtree_查找与返回边界.md#10.1_从业务对象走到一条查询路径)与[P26 插入](../../knowledge/kernel/data_structures/红黑树_rb-tree/P26_Linux红叶接入与插入修复.md#26.1_章节内容说明)，保留 193 个代码围栏和全部有效推导，完成路径/锚点同步。范围和未执行项见[B03o 记录](../../governance/migration/repository_textbook_refactor.md#1.4.25_B03o查询与插入阅读分工)。下一项 P11 删除、后继与替换，全仓仍未完成。


B03p 完成[P11 删除周期与完整模块](../../knowledge/kernel/data_structures/红黑树_rb-tree/P11_Linux_6.12_内核_rbtree_删除与缺黑修复.md#11.3.12_用完整模块观察取消请求)，保留原中文源码注释到唯一实现，修正后继身份、重复键、缺黑父槽和回调中间态。范围、有限 C 验证及目标未运行边界见[B03p 记录](../../governance/migration/repository_textbook_refactor.md#1.4.26_B03p对象摘除与缺黑修复)。P11 遍历/替换及整章组织继续 pending，全仓尚未完成。


B03q 完成[P27 遍历与销毁单元](../../knowledge/kernel/data_structures/红黑树_rb-tree/P27_Linux有序遍历与整树销毁.md#27.2.9_运行完整遍历与销毁模块)，以四键漏访反例解释中序取消与后序 safe 的不同条件，补齐完整模块、失败清理和唯一遍历实现。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.27_B03q有序推进与整树销毁)区分宿主/ARM 检查与目标未运行。下一项 P11 替换及最终分章，P11 与全仓仍未完成。


B03r 完成[P28 同键替换单元](../../knowledge/kernel/data_structures/红黑树_rb-tree/P28_Linux同键替换与旧对象退出.md#28.2.7_运行同键替换观察模块)，按 R0～R4 解释节点复制、回指、发布、缓存入口和旧对象回收，补齐完整 C 模块与唯一源码。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.28_B03r同键替换与旧对象退出)区分有限串行检查与目标/并发未验证。下一项 P11 最终分章，随后继续 P05 证据收束与工程扩展，P11 与全仓尚未完成。


B03s 将已修订内容完整组织为[P11 删除](../../knowledge/kernel/data_structures/红黑树_rb-tree/P11_Linux_6.12_内核_rbtree_删除与缺黑修复.md#11.1.3_一轮取消经过哪些状态)、[P27 遍历](../../knowledge/kernel/data_structures/红黑树_rb-tree/P27_Linux有序遍历与整树销毁.md#27.1_从一次取消走到整轮处理)和[P28 替换](../../knowledge/kernel/data_structures/红黑树_rb-tree/P28_Linux同键替换与旧对象退出.md#28.1_从保存地址走到交接地址)，保留全部有效推导、图与完整模块，同步入口和标题定位。守恒检查与边界见[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.29_B03s删除遍历与替换阅读分工)。下一项 P05 历史源码收束，然后继续尚待冷读的红黑理论/接口与 P12 工程扩展；全仓尚未完成。


B03t 完成 P05 收束：普通单旋与既有完整材料保留，内核部分移入[P29 旋转完成边界](../../knowledge/kernel/data_structures/红黑树_rb-tree/P29_普通旋转与Linux修复的完成边界.md#29.1_为什么没有一一对应的旋转调用)，在修复前提建立后解释回调中间态、比较辅助接口与可证版本差异。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.30_B03t普通旋转与内核完成边界)保存内容去向和验证限制。下一项从 P06 多路与红黑桥梁开始实际冷读，再推进 P07～P09/P12；全仓尚未完成。


B03u 完成 P06 的 6.1～6.4 读者入口、容量/区间和[完整 C 查找](../../knowledge/kernel/data_structures/红黑树_rb-tree/P06_2-3-4_树_从多路平衡到红黑树的结构桥梁.md#6.4.7_用完整C程序观察区间下行)，保留五张原图，用高度界和有限模型区分定义、维护与性能。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.31_B03u多路节点与区间查找)说明实际范围；P06 的更新、红黑映射和工程扩展仍 pending，下一项继续 6.5 插入的两种分裂时机，不能把前四节称为整章完成。


B03v 将 P06 插入单元完整组织为[P30 两种分裂时机](../../knowledge/kernel/data_structures/红黑树_rb-tree/P30_2-3-4树插入与分裂时机.md#30.3_运行完整的两种插入)，保留十一张图与推演，用完整 C++ 程序补齐临时容量、查重、精确资源预留和失败不改树。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.32_B03v多路插入与分裂时机)说明形状差异、保留依据与有限验证；P06 删除、红黑映射和扩展仍 pending，下一项继续 6.6 删除。


B03w 完整冷读 P06 原 6.6.1～6.6.9，组织为[P31 预修复删除](../../knowledge/kernel/data_structures/红黑树_rb-tree/P31_2-3-4树预修复删除.md#31.3_运行完整预修复删除)，保留四组图解、补齐内部命中三分支和资源寿命，提供完整 C++ 程序。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.33_B03w多路预修复删除)记录有限验证及范围；P06 的自底向上、红黑对照和后续扩展继续 pending，不把本单元称为全部删除重构完成。


B03x 将 P06 自底向上单元组织为[P32 下溢回溯](../../knowledge/kernel/data_structures/红黑树_rb-tree/P32_2-3-4树下溢回溯与根收缩.md#32.3_内部零键节点怎样继续传播)，保留原图例并补齐零键内部节点、孩子移交、完整 C++ 程序和同场景比较。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.34_B03x多路下溢回溯)记录范围与验证；下一项为 P06 红黑删除对照的前置、事实与阅读位置，映射及后续扩展仍 pending。


B03y 冷读并修订 P06 叶层/编码/回顾，将成熟删除比较组织为[P33](../../knowledge/kernel/data_structures/红黑树_rb-tree/P33_从多路删除到红黑缺口.md#33.1_在两套规则建立以后对照)，安排在 P07 定义之后，修正合并传播、阶段容量、后继身份与哨兵父槽。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.35_B03y多路编码与红黑缺口)区分黑高算术检查与完整实现；P06 页级索引/Maple 和 P07 全篇仍 pending，下一项继续 P06 6.9 实际冷读。


B03z 完整冷读 P06 原 6.9，组织为[P34 页级索引](../../knowledge/kernel/data_structures/红黑树_rb-tree/P34_从多路节点到页级索引.md#34.12_运行页请求与未命中的计数模型)，保留原概念和应用推演，修正页/缓存层次、相等键路由、定位符与读写比较；完整 C++ 四页模型解释请求减少为何不等于未命中同比减少。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.36_B03z页级索引与访问成本)记录官方资料和固定 ext4 格式证据。下一项 P06 6.10 Maple；P06 整章及全仓仍未完成。

B03aa 完整冷读 P06 原 6.10 与 P14，将重复的 VMA 概念收拢至[P14 范围实例](../../knowledge/kernel/data_structures/红黑树_rb-tree/P14_从地址查询到VMA范围修改.md#14.8_运行G与H的区间模型)，保留 G/H 推演并修正权限、pivot、TLB 与历史数据边界；新增 C++ 区间模型和[固定查询源码](../../research/source_reading/maple_tree/navigation/P01_Linux_6.12_Maple范围源码阅读索引.md#1.2_按读者问题进入证据)。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.37_B03aa范围契约与Maple入口)区分有限模型与目标运行。P06 分批内容已审完，下一项按依赖继续 P07；P15 只迁移四个查询函数体，其余仍待实际冷读。

B03ab 实际冷读 P07 的 7.1～7.3、7.4.1 和 7.6，补[静态性质检查器](../../knowledge/kernel/data_structures/红黑树_rb-tree/P07_红黑树_把_2-3-4_树映射成二叉表示.md#7.3.9_让程序区分三种非法结构)、统一黑高/高度口径并完成节点数归纳证明。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.38_B03ab红黑性质与高度证明)保留其余长单元为 pending，下一项继续 7.4.2 插入冲突；本批不把完整图或有限枚举当成全章完成。

B03ac 完整冷读 P07 原 7.4.2，将二十三张图与上下文提问组织为[P35 插入](../../knowledge/kernel/data_structures/红黑树_rb-tree/P35_红黑插入与红红冲突上推.md#35.1_从检查一棵树走到增加一个键)，补完整 C++ 程序、黑贡献证明、根收尾与多层上推；P07 保留桥接。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.39_B03ac红黑插入与角色上推)区分算法验证与目标运行，下一项继续 P07 删除缺黑，整章及全仓仍未完成。

B03ad 完整冷读 P07 原 7.4.3，组织为[P36 删除周期](../../knowledge/kernel/data_structures/红黑树_rb-tree/P36_红黑删除与缺黑位置传播.md#36.1_移走对象为何不一定马上产生缺口)，保留三十七张原图与全部分支，补缺口父槽、黑贡献证明、完整 C++ 删除及身份练习。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.40_B03ad红黑删除与缺口父槽)记录边界；下一项继续 P07 其余概念、映射和回顾，整章与全仓尚未完成。

B03ae 完整冷读 P07 剩余概念、映射与回顾，保留三十一张图，补[区间折叠实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P07_红黑树_把_2-3-4_树映射成二叉表示.md#7.5.12_保持键区间的折叠实验)，纠正编码容量、左倾变体和普通旋转的颜色边界。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.41_B03ae红黑映射与全章收束)记录各单元审查依据；P07 经连续批次完成适用检查，下一项 P08 工程结构，全仓仍未完成。

B03af 完成 P08 的入口与选型单元（8.1、8.2），以[任务排序实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P08_Linux_6.12_内核_rbtree_基础结构与工程模型.md#8.2.7_把排序契约变成可观察结果)建立对象身份、复合键和索引所有权，纠正固定版本比较辅助接口与历史场景边界。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.42_B03af业务排序与工程入口)列出检查与限制；P08 的 8.3、8.4 仍待完整冷读和重构，整章保持 pending，下一项继续节点表示。

B03ag 保留 P08 已讲清的根初始化推导，补[根值与对象寿命实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P08_Linux_6.12_内核_rbtree_基础结构与工程模型.md#2%29_观察根值复制与对象存活)，修正空树下行、游离约定和增广删除文件归属。[记录](../../governance/migration/repository_textbook_refactor.md#1.4.43_B03ag根值与游离约定)区分宿主执行、ARM 前端检查和未执行目标验证；P08 后半已完整冷读，但父色布局、重复实现片段与其他结构单元仍需整改，整章保持 pending。

B03ah 收束 P08 剩余表示单元，补[父色整数实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P08_Linux_6.12_内核_rbtree_基础结构与工程模型.md#8.4.3_为什么颜色可以使用指针低位存储)及[布局状态导读](../../research/source_reading/rbtree/navigation/P07_节点布局与编码状态导读.md#7.2_沿一个节点的成员周期读写字段)，集中十八处固定定义片段，纠正第二低位、位宽、重复键、缓存取舍和无锁查询的前提。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.44_B03ah父色编码与表示收束)列出保存依据与验证边界；P08 各单元已实际冷读和适用检查，下一项 P09，全仓继续。

B03ai 冷读并修订 P09 的 9.1 与 9.2.1～9.2.4，以[双成员 C 实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P09_Linux_6.12_内核_rbtree_嵌入式节点与使用者接口.md#%281%29_两个嵌入成员还原同一个任务)区分偏移、成员身份、const 和对象复制；保留原布局图，修复复合键图的双左孩子错误。新增固定 container_of 实现讲解，细节见[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.45_B03ai嵌入成员与对象还原)。P09 后续比较、性能、寿命及接口单元继续，整章仍 pending。

B03aj 完成 P09 的 9.2.5～9.2.7 冷读与修订，补[比较契约 C 实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P09_Linux_6.12_内核_rbtree_嵌入式节点与使用者接口.md#%281%29_让同一个比较规则走两种调用路径)，将无条件地址排序改为稳定业务 id，区分插入方向和旋转后等价区间，并展开间接调用与缓存地址依赖。[批次记录](../../governance/migration/repository_textbook_refactor.md#1.4.46_B03aj比较政策与成本边界)记录验证和保留依据；下一项节点寿命，P09 仍 pending。

B03ak 收束 P09 的 9.2.8～9.2.9，[双索引寿命 C 模型](../../knowledge/kernel/data_structures/红黑树_rb-tree/P09_Linux_6.12_内核_rbtree_嵌入式节点与使用者接口.md#%281%29_两个入口关闭之后谁还在使用对象)以 S0～S5 连接入口槽、引用持有和最终回收，修正 RCU 片段的旧字段改写与锁/RCU/引用计数的混用。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.47_B03ak入口引用与回收条件)记录有限验证；下一项 9.3，整章仍 pending。

B03al 将 P09 原使用者长单元独立为[P37 调用者框架](../../knowledge/kernel/data_structures/红黑树_rb-tree/P37_构建rbtree调用者接口.md#37.16_运行完整的私有调用者框架)，保留图解并修正重复键、比较、根槽、移除输出与并发边界；补完整内核 C 示例、U0～U5 和失败清理。P09 留有阅读桥接，原人工状态不变，P37 默认红色；[记录](../../governance/migration/repository_textbook_refactor.md#1.4.48_B03al调用者框架与完整示例)说明验证及未执行目标项。下一项 P12 工程扩展，全仓继续。

B03am 完成 P12 引入与 cached 单元冷读，以[完整缓存模块](../../knowledge/kernel/data_structures/红黑树_rb-tree/P43_反复取首与最左缓存.md#43.6.1_运行缓存一致性实验)演示缓存独立不变量、插入/删除返回和普通删除反例，新增固定模块导读及唯一实现入口。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.49_B03am最左缓存与一致性)记录验证边界；P12 增强树、并发和后续单元仍 pending。

B03an 完成 P12 增强单元，以[闭区间模块](../../knowledge/kernel/data_structures/红黑树_rb-tree/P44_区间查询与子树摘要.md#44.9.1_运行完整区间摘要实验)推导摘要的维护代价、三个回调和 A0～A5，补齐旋转继承前提、后继两段传播及偏大也会漏查的反例；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.50_B03an子树摘要与增强回调)区分宿主语义与目标运行。下一项 12.4 外部同步，P12 与全仓仍未完成。

B03ao 完成 P12 并发单元冷读，以[双线程 C 实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P45_完整操作与返回对象的并发保护.md#45.3.1_用两个线程观察复制值与删除)区分锁内副本与对象寿命，并核对查重事务、向下漏查、父链及 RCU 发布边界；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.51_B03ao并发观察与结果寿命)保留有限验证范围。下一项 12.5 完整示例的职责与调用关系，P12 和全仓继续。

B03ap 冷读 P12 12.5，按九个原知识单元[回访完整调用者示例](../../knowledge/kernel/data_structures/红黑树_rb-tree/P45_完整操作与返回对象的并发保护.md#45.8_回到调用者接口核对持有权)，统一 P37 程序的比较函数并收拢重复片段，保留遍历/销毁与寿命边界；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.52_B03ap调用者实例回访与比较收敛)逐项说明去向和重验。下一项 12.6 验证，P12 和全仓仍未完成。

B03aq 完成 P12 12.6/12.7 冷读与改写，用[完整 C 检查器](../../knowledge/kernel/data_structures/红黑树_rb-tree/P46_独立验证树形与派生状态.md#46.10.1_运行有界快照检查器)建立已知对象、独立摘要、祖先界与错误返回，再以具体反例收束接口误区；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.53_B03aq联合不变量与有限证据)保留验证限制。下一项 12.8 固定内核场景与章末收束，P12/全仓继续。

B03ar 完成 P12 剩余[固定内核场景](../../knowledge/kernel/data_structures/红黑树_rb-tree/P47_从内核使用场景选择索引.md#47.1_Linux_rbtree_在内核中的典型使用场景)和章末收束，核对十份官方固定文件与十八个函数，纠正调度排序、timerqueue 返回、epoll 注册/就绪及范围端点的混同；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.54_B03ar真实调用场景与P12收束)记录版本和未执行项。P12 经连续批次完成实际审查，下一项 P13，树专题与全仓仍未完成。

B03as 完成 P13 全篇冷读与改写，保留二十键贯穿实例和七张机制图，纠正 B 树记录重复、B+ 相等路由与分裂分隔混用；[完整页模型](../../knowledge/kernel/data_structures/红黑树_rb-tree/P13_再扩展到_B_树与_B+_树.md#%281%29_运行等值路由与叶分裂模型)验证固定高度下的插入、查询及失败不改状态。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.55_B03as页记录归属与叶分裂)列出检查和边界。下一项 P15；树专题和全仓继续。

B03at 完成 P15 开篇及 15.1～15.3，按固定实现纠正树根直存、外部锁声明与 RCU 节点复用的混同；[树模式导读](../../research/source_reading/maple_tree/navigation/P03_树对象与模式选择.md#3.2_从未发布到受保护使用)连接七个唯一函数和字段定义。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.56_B03at共享树与模式责任)记录范围与未运行项。下一项 15.4 节点布局及 15.5 编码，P15 与全仓仍未完成。

B03au 将 P15 15.4 落实为[P38 节点与空洞](../../knowledge/kernel/data_structures/红黑树_rb-tree/P38_Maple节点中的范围与空洞.md#38.1_从一个共享根继续向下)，保留七 VMA 地址图并修正 NULL 分区、叶/非叶职责、构建容量及 union 解释；完整 C++ 模型与固定布局分别验证语义和字节边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.57_B03au节点分区与空洞成本)记录证据和局限。下一项 P15 15.5 编码，全仓继续。

B03av 完成 P15 15.5 [字段编码](../../knowledge/kernel/data_structures/红黑树_rb-tree/P52_按字段区分Maple编码与错误状态.md#52.1.4_用定宽整数观察错误掩码)，区分节点类型、父槽、两种根标记、保留 entry 与独立错误状态，补齐完整 C11 整数模型及固定 helper。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.58_B03av字段编码与状态边界)列出静态证据和模型限度。下一项 15.6/15.7 游标状态周期，P15 与全仓仍未完成。

B03aw 完成 P15 15.6 的[P39 游标周期](../../knowledge/kernel/data_structures/红黑树_rb-tree/P39_Maple操作游标的暂停与继续.md#39.3_沿S0到S6比较暂停与重置)拆分与实际改写，核对 15.7 八段查询场景并修正快速点查状态承诺；完整私有模块和源码模块按 S0～S6 比较 pause/reset 与边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.59_B03aw游标暂停与查询状态)保留目标未运行限制。下一项 P15 15.8 普通 API，全仓继续。

B03ax 完成 P15 15.8 的[P40 普通接口](../../knowledge/kernel/data_structures/红黑树_rb-tree/P40_Maple普通接口中的范围与查询.md#40.2_同一棵树中的覆盖与拒绝覆盖)拆分与实际改写，原三个小节保留桥接，八个普通函数改为唯一源码展开。完整 C 模块比较覆盖、拒绝覆盖、两种清除及终止游标；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.60_B03ax普通接口范围契约)区分前端/宿主和未执行的目标验证。下一项 P15 15.9 高级写入资源与锁协议，全仓继续。

B03ay 完成 P15 15.9 的职责改写与[P41 写入准备](../../knowledge/kernel/data_structures/红黑树_rb-tree/P41_Maple写入准备与锁边界.md#41.3_沿S0到S5区分位置与资源)完整单元，以外部锁私有模块串起准备、取消、兑现与清理；原 API 分组与分层图保留并纠正边界，两处 vma_find 函数体移为唯一实现入口。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.61_B03ay写入准备与资源协议)记录验证限制。下一项 P15 15.10/15.11 的 VMA 接入与包装契约，全仓继续。

B03az 完成 P15 15.10/15.11 的 VMA 接入与边界改写，保留原两节入口和两张图的教学任务，补状态所有权、两种初始化、错误映射与完整[C 边界实验](../../knowledge/kernel/data_structures/红黑树_rb-tree/P53_VMA游标怎样翻译范围请求.md#53.2.4_运行边界等价性实验)。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.62_B03azVMA游标与边界适配)记录固定包装验证及真实目标限制。下一项 P15 15.12～15.17 查询场景与收束，全仓继续。

B03ba 冷读并收束 P15 15.12～15.17：查询/前驱例子按固定契约保留，补两个输出与返回范围边界；原 E/F/G 撤销进入[P42 两棵树](../../knowledge/kernel/data_structures/红黑树_rb-tree/P42_撤销映射中的两棵Maple树.md#42.3_沿S0到S5观察职责转移)，总图纠正为职责图，未落地的旧第16～19章安排替换为真实模块与研究边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.63_B03ba查询收束与撤销两棵树)记录八函数、分区模型和未执行项。P15 及 B03 数据结构正文完成本轮逐篇审查；下一项 B04 kref 问题入口与生命周期路线，全仓继续。

B04a 进入 kref：P01 前六节从同步借用推进到独立持有，以[完整 C 模型](../../knowledge/kernel/object_lifetime/kref/P01_kref_要解决什么问题.md#1.6.1_运行完整的责任交接模型)解释引用份额、成功/拒绝交付及 S0～S5 回收周期，保留后半章与原人工状态。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.64_B04a引用责任与交付周期)记录固定两份证据和有限测试；下一项 P01 1.7～1.20 的访问边界及异步反例，整章仍 pending。

B04b 收束 P01 1.7～1.20：修正字段锁、设备在线、lookup 取引用窗口、计数快照和 handoff 的证明边界，用[完整内核 C 模块](../../knowledge/kernel/object_lifetime/kref/P01_kref_要解决什么问题.md#1.16.1_运行一次真实工作交付)解释预留、拒绝归还及回调代码退出。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.65_B04b访问边界与异步交付)记录五路径替身检查及未执行目标验证。P01 经两批完成作者审查，人工状态保留；下一项 P02 源码结构与权威实现入口，全仓继续。

B04c 实际重写 P02 2.1～2.6，按固定版本建立对象/kref/refcount/atomic 层次，纠正仅为类型包装的解释，以[八位 C 模型](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.5.1_用八位模型观察回绕的代价)展开假零、饱和泄漏及模型/实现差异。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.66_B04c计数层次与饱和契约)记录 1001 组模型检查和证据范围。下一项 P02 2.7～2.12 嵌入布局与回调；P02 仍 pending，全仓继续。

B04d 实际重写 P02 2.7～2.12，保留原阅读批注，沿[非首成员的回调地址](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.9_container_of_是理解_kref_的关键)讲清嵌入存储、类型配对、独立控制块的额外责任及初始引用；复用既有宏讲解和双成员实验。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.67_B04d嵌入地址与回调契约)记录五路径与 ARM 重验边界。下一项 P02 2.13 的具体实现及与 P05/P11 的重复展开，P02 和全仓仍未完成。

B04e 重构 P02 2.13 并建立[普通引用源码路线](../../research/source_reading/kref/navigation/P01_Linux_6.12_kref源码阅读索引.md#1.2_按问题进入已落地证据)，将同版本普通函数/类型集中为唯一展开，保留 P02/P05/P11 的应用与概念职责，纠正 signed_wrap、must_check 与返回值边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.68_B04e普通引用链与编译边界)记录 21 个固定 helper 边界与编译诊断。下一项 P02 2.14 静态初始化及后续单元，相关整章与全仓仍未完成。

B04f 完成[P02 静态初始化](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.14.2_运行一个不释放静态内存的完整模块)及 P05 对应入口，补逐层宏证据、自动/静态存储区分与完整模块。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.69_B04f静态初始化与存储寿命)记录语法正反例和验证边界；下一项 P02 2.15 以后，整章与全仓继续。

B04g 完成[P02 普通引用与观察](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.17.1_运行快照与持有的对照程序)及 P05 5.5～5.6，补完整 C 对照、带动作的状态地址图和归还时序。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.70_B04g普通操作与计数快照)记录边界与验证；下一项 P02 2.19 以后的完整对象模板，整章与全仓仍未完成。

B04h 完成[P02 对象模板](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.19_标准自定义引用对象模板)、类型封装、成员布局与容器对照，新增完整模块并修正告警后继续解引用的错误模式。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.71_B04h对象模板与失败清理)记录失败路径验证；下一项 2.23 C++ 对照与后续资源/发布边界。

B04i 完成[P02 C++ 对照](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.23.1_用完整程序观察自动归还)以及回调选择、kfree 签名、成员位置和多机制状态边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.72_B04i管理动作与清理策略)记录 C++ 程序与 C 回调正反例；下一项 P02 2.28 以后的创建、发布及全章收束。

B04j 完成[P02 发布与容器责任](../../knowledge/kernel/object_lifetime/kref/P02_源码入口与结构定义.md#2.30.1_设计_A_容器持有引用)及章末收束；本轮整章审查完成，人工评审状态不因此升级。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.73_B04j容器发布与P02收束)记录控制路径及未执行项。下一项 P03 生命周期状态机，P05/P11 局部修复后仍待后续完整审查。

B04k 重构[P03 开篇与初始责任](../../knowledge/kernel/object_lifetime/kref/P03_kref_生命周期状态机.md#3.3.1_用C模型观察仍持有却被拒绝)，以完整 C 模型区分入口、业务许可和存储保留，修复直接发布和初始份额的绝对化解释。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.74_B04k生命周期状态轴与初始责任)记录模型边界；下一项 P03 3.5～3.10，整章仍 pending。

B04l 重构[P03 普通引用与清理](../../knowledge/kernel/object_lifetime/kref/P03_kref_生命周期状态机.md#3.7.1_release_阶段_对象销毁点)，以已有完整实验回访前提、返回值和资源退出，补链表诊断的具体状态前提。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.75_B04l普通归还与清理诊断)记录固定函数观察；下一项 P03 3.8～3.10 责任表及错误交付。

B04m 重构[P03 责任表与错误交付](../../knowledge/kernel/object_lifetime/kref/P03_kref_生命周期状态机.md#%287%29_所有权表要补充失败路径和取消路径)，保留全部持有者及十项责任表阅读入口，以 C 模型约束取消语义，补完成路径另取份额时队列份额的退出。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.76_B04m工作票据与责任转交)记录六条轨迹；下一项 P03 3.11 以后的业务关闭、完整流程和章末收束。

B04n 收束[P03 完整关闭周期](../../knowledge/kernel/object_lifetime/kref/P03_kref_生命周期状态机.md#3.16_一个完整的生命周期模板)，保留十八节及全部子标题职责，补入口转交、对象锁内停止、旧读者拒绝与最终清理的同一组阶段。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.77_B04n业务关闭与P03收束)列出八组控制检查和目标未执行项；P03 完成本轮适用审查，下一项 P04，人工评审状态未变，全仓继续。

B04o 完成[P04 三条规则](../../knowledge/kernel/object_lifetime/kref/P04_kref_三条核心规则.md#4.12_mutex/list_lookup_的最小模型)全篇冷读和改写，保留二十节阅读任务，明确直接转交、短借用、拒绝出口以及三种查找协议的保证与代价。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.78_B04o三条规则与协议前提)记录固定文档证据和复用实验重验；下一项 P05 后续接口，全仓继续。

B04p 改写[P05 条件取得](../../knowledge/kernel/object_lifetime/kref/P05_基础_API_调用前提与状态转换.md#5.7.2_kref_get_unless_zero%28%29_的使用场景)，以完整 C11 模型解释比较失败为何重查，并建立[固定条件模块](../../research/source_reading/kref/navigation/P03_条件取得与查找窗口导读.md#3.2_从观察到自己持有)与唯一实现。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.79_B04p条件取得与比较重试)记录正常和异常分支边界；下一项 P05 锁组合，P05 整章与全仓仍未完成。

B04q 完成[P05 锁交接](../../knowledge/kernel/object_lifetime/kref/P05_基础_API_调用前提与状态转换.md#5.8.2_kref_put_mutex%28%29_的典型用途)和固定实现，纠正先归零后加锁的旧顺序，完整模块串起非拥有索引、慢路径重查与回调解锁；同步修正 P09 对应事实入口。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.80_B04q最后减少与锁交接)记录六模块组、十分支与未执行目标项。下一项 P05 剩余初始化、封装和章末收束，P09 全篇仍待后续重构。

B04r 收束[P05 类型契约与章末应用](../../knowledge/kernel/object_lifetime/kref/P05_基础_API_调用前提与状态转换.md#5.10_API_封装模板)，修正初始化形式与存储期混同、告警后继续解引用、查找封装与内存序的过度保证；已验证完整程序保留。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.81_B04r类型契约与P05收束)说明保留依据和验证范围；P05 本轮作者审查完成，下一项 P06，人工状态不变，全仓继续。

B04s 重构[P06 关闭与资源边界](../../knowledge/kernel/object_lifetime/kref/P06_release_回调与复杂销毁模式.md#6.2.2_运行一个由管理者等待借用退出的模块)的 6.1～6.4，以完整内核模块串起关闭提交、等待借用、管理者归还和最后清理。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.82_B04s管理者等待与资源归属)记录九组控制检查和未执行目标项；P06 仍 pending，下一项可见性、上下文与异步重启边界，全仓继续。

B04t 完成[P06 可见性与上下文](../../knowledge/kernel/object_lifetime/kref/P06_release_回调与复杂销毁模式.md#6.5_外部可见性_脱链应该由谁负责)的 6.5～6.6，保留全部阅读任务，用既有完整程序比较三种查找协议、回调锁交接和自等待。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.83_B04t入口撤下与回调上下文)记录保留与未执行验证；下一项 6.7 异步启动，P06 仍 pending。

B04u 重构[P06 异步退出](../../knowledge/kernel/object_lifetime/kref/P06_release_回调与复杂销毁模式.md#6.7.3_release_和_timer_的收尾关系)全单元，加入 timer 改期/关闭的 C 模型及[固定源码模块](../../research/source_reading/kref/navigation/P05_定时器重启与退出导读.md#5.2_从排队到最终关闭)，修正把启动次数、回调次数和引用数直接对应的错误。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.84_B04u异步票据与定时器重启)记录分支证据和目标未验证项；下一项 6.8～6.12，P06/P13 与全仓仍未完成。

B04v 收束[P06 回收排序与诊断](../../knowledge/kernel/object_lifetime/kref/P06_release_回调与复杂销毁模式.md#6.8.1_release_和_RCU_的边界)的 6.8～6.12，保留两份完整程序及固定实现，修正把 RCU 对象一律延迟 release、把未告警当退出证明等概括。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.85_B04v回收排序与P06收束)记录无须改写的依据和验证边界；P06 本轮作者审查完成，下一项 P07，全仓继续。

B04w 冷读 P07 全篇，先完成[交付责任入口](../../knowledge/kernel/object_lifetime/kref/P07_handoff_所有权转移模型.md#7.2.1_指针传递不等于引用转移)的 7.1～7.2：用完整 C 程序区分地址复制、独立份额、指定份额转交和借用窗口。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.86_B04w交付责任与借用窗口)记录适用检查；下一项 7.3 真实异步接收，P07 仍 pending。

B04x 完成[P07 异步交付场景](../../knowledge/kernel/object_lifetime/kref/P07_handoff_所有权转移模型.md#7.3.5_completion_场景里的引用归属)的 7.3，以完整模块比较事件、超时、工作退出和引用归还；修正 running/pending、timer 改期、集合并非自动持有等旧概括。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.87_B04x完成事件与异步交付)记录七组替身检查及目标未执行项。下一项 7.4 契约与后续模型，P07 仍 pending。

B04y 收束[P07 契约与完整请求](../../knowledge/kernel/object_lifetime/kref/P07_handoff_所有权转移模型.md#7.6.1_一个完整请求对象_handoff_示例)的 7.4～7.8，新增同一请求的转交/共享模块，以十组宿主控制路径和 ARM 前端核对入队、出队、执行及拒绝。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.88_B04y请求双协议与P07收束)记录前提与未执行目标项；P07 本轮作者审查完成，下一项 P08，全仓继续。

B04z 冷读 P08 全篇，先重写[8.1～8.3 查找取得窗口](../../knowledge/kernel/object_lifetime/kref/P08_lookup_场景与_kref_get_unless_zero().md#8.3.1_正确模型一_在拥有型槽内取得普通引用)，用既有完整登记模块区分地址期限、正计数和独立份额，补齐两种交错及重复撤下规则。后续条件取得与各容器错误已记入[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.89_B04z拥有型查找与首次取得)，P08 仍 pending。

B04aa 完成[P08 条件取得单元](../../knowledge/kernel/object_lifetime/kref/P08_lookup_场景与_kref_get_unless_zero().md#8.4.3_kref_get_unless_zero%28%29_仍然需要锁或_RCU)，按同一非拥有索引解释地址保护、锁外归零、回调等待与比较重试，复用完整 C11 模型。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.90_B04aa条件取得与回调等待)保留验证边界；继续 8.5 容器，P08 未标完成。

B04ab 完成[P08 三类容器](../../knowledge/kernel/object_lifetime/kref/P08_lookup_场景与_kref_get_unless_zero().md#8.5.2_xarray_lookup_的引用规则)，新增完整 XArray 模块及固定整数索引源码导读，纠正重复加锁、重复撤下与 IDR 字段发布顺序。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.91_B04ab容器锁与编号发布)列出六组替身检查与目标边界；继续 8.6～8.9，P08 仍 pending。

B04ac 收束[P08 返回责任与退出](../../knowledge/kernel/object_lifetime/kref/P08_lookup_场景与_kref_get_unless_zero().md#8.6_lookup_API_契约_返回裸指针还是返回引用)的 8.6～8.9，修正持引用后字段写入、重复删除和普通 get 零值诊断边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.92_B04ac查找返回契约与关闭收束)记录保留与验证依据；P08 分批作者审查完成，下一项 P09，全仓继续。

B04ad 冷读 P09 全篇，先重写[9.1～9.2 锁职责入口](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.2.1_kref_和锁分别保护什么)，保留人工批注，用既有完整服务模块说明共享状态、非嵌套关闭与保证时点。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.93_B04ad锁职责与分步关闭)记录剩余问题，P09 仍 pending。

B04ae 完成[P09 9.3.1～9.3.6](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.3.2_remove_时_先_unlink_再_put_但必须匹配集合引用)，保留已讲清的成员移除推导与人工文字，只补有效参数前提和告警显式返回；重写取得、字段同步、借用期限及集合模型。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.94_B04ae成员责任与诊断控制流)记录具体保留依据；继续 9.3.7 双状态，P09 仍 pending。

B04af 完成[P09 9.3.7～9.3.9](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.3.7_对象状态_集合锁与对象锁组合)，保留手工插锁与注释，解释成员/业务/引用三组状态及嵌套依赖，补编号冲突与创建失败退出，移除虚构异步收尾保证。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.95_B04af双状态与嵌套锁)记录 ARM 前端及保留依据；下一项 9.4，P09 仍 pending。

B04ag 完成[P09 9.4 最后归还](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.4.5_kref_put_mutex%28%29_的典型模式)，复用完整非拥有索引模块，按实际慢路径重查、回调接锁和上下文比较普通/特殊归还；保留原阅读旁注并校正边界。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.96_B04ag最后归还与回调接锁)记录证据及未执行项；继续 9.5，P09 仍 pending。

B04ah 完成[P09 9.5 调用上下文](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.5.5_对象锁内只做决定_实际_put_尽量放到锁外)，明确中断参数不自动拥有引用、关闭标志不产生份额，以及嵌入锁、等待环与业务停止的分别保证。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.97_B04ah归还上下文与关闭票据)记录验证边界；继续 9.6～9.8，P09 仍 pending。

B04ai 完成[P09 完整链表服务与章末收束](../../knowledge/kernel/object_lifetime/kref/P09_kref_与锁的组合.md#9.6.1_一个完整的锁_+_kref_对象模板)，全章进入作者 validated，人工状态不变。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.98_B04ai完整链表服务与锁组合收束)记录六组宿主检查和 ARM 前端边界；下一项 P10 RCU 组合。

B04aj 冷读 P10 全文，完成[10.1～10.2 地址窗口与退休顺序](../../knowledge/kernel/object_lifetime/kref/P10_kref_与_RCU.md#10.2.1_RCU_和_kref_分别保护什么)，以四条 C 轨迹纠正所有 RCU 查找都只能条件 get 的绝对化。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.99_B04ajRCU取得窗口与退休顺序)保留未收束项：实际模板的发布责任、重复移除、业务检查时点和子资源规则。P10 pending，下一项 10.3～10.4。

B04ak 完成[P10 10.3～10.4 完整查找与撤下](../../knowledge/kernel/object_lifetime/kref/P10_kref_与_RCU.md#10.3.1_基础对象模型)，新增 RCU 模块、唯一摘链实现与回调退出证据。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.100_B04akRCU完整查找与回调退出)记录八组宿主和 ARM 前端边界；下一项 10.5～10.10，P10 仍 pending。

B04al 收束[P10 10.5～10.10](../../knowledge/kernel/object_lifetime/kref/P10_kref_与_RCU.md#10.5.3_子资源释放不能早于_RCU_读者)，以访问者期限替代子资源必须和外壳同时释放的绝对化，章末回访统一到已验证模块。P10 进入作者 validated，人工状态不变。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.101_B04alRCU字段子资源与章末收束)记录保留程序与未执行验证；下一项 P11 对象框架边界。

B04am 冷读 P11 全章，完成[11.1～11.2 需求与计数工具](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.2.3_kref_对象生命周期引用计数封装)，复用已验证对象说明应用清理与引用原语的分工。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.102_B04am计数工具与对象层次入口)记录固定内存序文档核对；后续 kobject、设备注销、devm 与同一分配双引用退出继续，P11 pending。

B04an 完成[P11 11.3 kobject完整周期](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.3.1_kobject_不只是引用计数)，新增类型清理模块与固定实现，核对初始责任、主动撤下、父关系和延迟配置。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.103_B04ankobject身份与类型清理)记录七组宿主及ARM前端；下一项11.4设备框架，P11仍pending。

B04ao完成[P11 11.4.1～11.4.3设备引用](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.4.1_device_driver_core_已经封装好的对象模型)，加入完整设备模块并纠正注销/最终回收、devm/引用以及回调优先级。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.104_B04ao设备注销与资源退出)记录八组宿主与ARM前端边界；下一项class、bus及私有引用协议，P11仍pending。

B04ap完成[P11 11.4.4～11.4.5分类与总线](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.4.4_class_release_也不是_my_obj_release)，区分公共描述和内部对象、两类class回调及临时份额的归还。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.105_B04ap分类描述与内部引用)记录固定源码核对及未运行边界；下一项11.5私有引用协议，P11仍pending。

B04aq完成[P11 11.5私有会话协议](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.5.4_一个典型的分层结构)，用完整C模块验证独立会话持有设备份额，明确关闭门、统计读取和单一最终回收。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.106_B04aq独立会话与设备份额)列出十组宿主及ARM前端边界；下一项11.6～11.10章末收束，P11仍pending。

B04ar收束[P11 11.6～11.10对象边界](../../knowledge/kernel/object_lifetime/kref/P11_kref_refcount_t_kobject_的边界.md#11.9_本章检查清单)，校正release前置退出与框架优先选型，加入三道推理题，P11进入作者validated，人工状态不变。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.107_B04ar对象层次章末收束)记录保留完整程序及验证边界；下一项P12错误模式。

B04as冷读P12全文，完成[12.1～12.2诊断入口](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.2.1_调试工具先导)，以C离线账本和固定诊断文档区分责任错误、活动份额与证据缺失。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.108_B04as责任日志与诊断边界)记录六轨迹、两变体及未执行内核工具；下一项12.3基础引用错误，P12仍pending。

B04at完成[P12 12.3.1～12.3.2](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.3.1_错误一_少_get_异步路径_UAF)，按共享/转交/借用排查少取得，按文件实例最终清理排查漏归还。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.109_B04at异步与文件份额排查)记录三组C片段验证和固定源码边界；下一项12.3.3多put，P12仍pending。

B04au完成[P12 12.3.3～12.3.4](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.3.3_错误三_多_put_提前_release_或_underflow)，明确候选引用的失败回滚与成功交付，以及put后仍需哪项保护。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.110_B04au失败出口与归还后访问)记录四组固定引用C夹具；下一项12.4查找与交付错误，P12仍pending。

B04av完成[P12 12.4查找与交付](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.4.1_错误五_lookup_后无保护_get)，按地址期限和正计数选择取得，补齐始终消费包装及调用方影响。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.111_B04av查找窗口与交付返回)记录两新增加十既有宿主检查；下一项12.5退出错误，P12仍pending。

B04aw完成[P12 12.5最后清理与摘链](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.5.2_错误八_release_时对象仍挂在全局结构中)，区分延迟清理和业务复活、拥有型集合与非拥有索引，补慢路径重查时序。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.112_B04aw最后清理与索引退出)记录保持既有程序与未执行项；下一项12.6并发/API误用，P12仍pending。

B04ax完成[P12 12.6并发与API误用](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.6_并发与_API_误用_kref_不是锁_也不是状态判断)，分开字段同步、计数重置、快照和条件返回，并把可能睡眠的业务过滤移出普通RCU读区。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.113_B04ax字段与引用资格)记录四组固定函数检查；下一项12.7退出上下文，P12仍pending。

B04ay完成[P12 12.7～12.8退出与设备诊断](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.7_remove_上下文和辅助_API_引用之外还有收尾协议)，区分资源排空与外壳归还、回调上下文与独占清理责任、设备公开接口与私有桥接。[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.114_B04ay退出上下文与设备边界)记录复核范围；下一项12.9～12.10，P12仍pending。

B04az完成[P12诊断方法、练习与章末回顾](../../knowledge/kernel/object_lifetime/kref/P12_典型错误模式与调试线索.md#12.10.2_最小审查流程)，P12全章作者审查收束，验证边界见[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.115_B04az诊断章末收束)。清单为641项：234 validated、389 pending、18 supporting_pending；下一项P13工程模板，不表示全仓完成。

B04ba全量冷读P13原材料，完成[13.1～13.3模板入口、命名与创建](../../knowledge/kernel/object_lifetime/kref/P16_对象创建与失败清理模板.md#16.2.2_子资源准备可能失败时_如何统一回滚)，提供三阶段失败的完整模块与八例宿主检查。问题盘点和未执行项见[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.116_B04ba创建契约与失败模板)。P13仍pending，下一项13.4集合发布与撤下。

B04bb完成[P13 13.4.1拥有型链表模板](../../knowledge/kernel/object_lifetime/kref/P17_拥有型链表工程模板.md#17.1_拥有型链表的发布与撤下)，复用完整服务，明确发布新增、撤下配对、调用者资格和关闭后拒绝；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.117_B04bb链表模板责任闭环)记录既有验证复核。下一项13.4.2哈希与执行上下文，P13仍pending。

B04bc完成[P13 13.4.2哈希模板](../../knowledge/kernel/object_lifetime/kref/P18_拥有型哈希与IRQ工程模板.md#18.1_拥有型哈希与IRQ上下文)，新增完整拥有型哈希服务与七组宿主协议检查；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.118_B04bc哈希模板与IRQ边界)记录配置与未运行项。下一项13.4.3 XArray，P13仍pending。

B04bd完成[P13 13.4.3 XArray模板](../../knowledge/kernel/object_lifetime/kref/P19_XArray身份与删除工程模板.md#19.1_整数索引与期待对象删除)，明确内部锁与对象保护窗口、成员份额及编号复用后的期待对象删除；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.119_B04bd索引模板与身份删除)记录三项新增及六项既有检查。下一项模板单元结构分拆与13.5异步责任，P13仍pending。

B04be将成熟创建与集合单元完整拆为[P16～P19模板分支](../../knowledge/kernel/object_lifetime/kref/大纲.md#1.14_工程模板)，P13保留入口和后续单元，深链及评审新节点已同步；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.120_B04be工程模板结构分拆)记录守恒核对与无运行变更。清单645项：238 validated、389 pending、18 supporting_pending；继续P13 13.5异步责任。

B04bf完成[P20工作交付与关闭模板](../../knowledge/kernel/object_lifetime/kref/P20_工作交付与关闭工程模板.md#20.1_先选择分享还是转交)，P13 13.5.1保留导航，完整模块十例宿主及ARM前端通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.121_B04bf工作交付与关闭模板)说明状态时序和未运行项。清单646项：239 validated、389 pending、18 supporting_pending；继续P13定时器及完成事件。

B04bg完成[P21定时器交付与同步关闭](../../knowledge/kernel/object_lifetime/kref/P21_定时器交付与同步关闭模板.md#21.1_先把排队状态与对象责任分开)，以完整模块对照回调归还和取消者接管，保留原票据与周期借用边界；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.122_B04bg定时器交付与同步关闭)记录七组宿主、ARM前端及未运行项。清单647项：240 validated、389 pending、18 supporting_pending；继续P13完成事件，P13仍pending。

B04bh完成[P22完成事件与等待者](../../knowledge/kernel/object_lifetime/kref/P22_完成事件与等待者工程模板.md#22.1_等待之前先取得合法对象)，保留完整既有模块，补输入资格、事件与退出、广播与代次条件；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.123_B04bh完成事件与等待者模板)说明保留依据和验证边界。清单648项：241 validated、389 pending、18 supporting_pending；继续P13错误回滚，P13仍pending。

B04bi完成[P23分阶段失败与回滚](../../knowledge/kernel/object_lifetime/kref/P23_分阶段失败与资源回滚模板.md#23.1_先列出失败时已经成立的责任)，用完整C程序验证十二条阶段路径，按资源责任纠正清理风格的绝对化；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.124_B04bi分阶段失败与资源回滚)列出保留内容和验证边界。清单649项：242 validated、389 pending、18 supporting_pending；继续P13删除/排空，P13仍pending。

B04bj完成[P24删除入口与活动排空](../../knowledge/kernel/object_lifetime/kref/P24_删除入口与活动排空工程模板.md#24.1_关闭业务不等于回收所有对象)，保留完整管理者模块，核对业务门、队列等待、集合与管理者份额及旧用户资源期限；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.125_B04bj删除入口与活动排空)保留证据边界。清单650项：243 validated、389 pending、18 supporting_pending；继续P13 RCU与弱缓存，P13仍pending。

B04bk完成[P25 RCU查找与业务关闭](../../knowledge/kernel/object_lifetime/kref/P25_RCU查找与业务关闭工程模板.md#25.1_同一对象上有三组独立状态)，保留完整RCU模块与既有八组验证边界，明确表份额、重复撤下和回调退出；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.126_B04bkRCU查找与业务关闭)记录证据复核。清单651项：244 validated、389 pending、18 supporting_pending；继续P13弱缓存，P13仍pending。

B04bl完成[P26弱缓存撤销与RCU回收](../../knowledge/kernel/object_lifetime/kref/P26_弱缓存撤销与RCU回收模板.md#26.1_新读区为什么救不了旧缓存)，新增完整单槽模块，修正缓存残留旧地址与新读区无法补救的缺口；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.127_B04bl弱缓存撤销与RCU回收)记录九组宿主、ARM及边界。清单652项：245 validated、389 pending、18 supporting_pending；继续P13父子对象，P13仍pending。

B04bm完成[P27父子桥接与非拥有链表](../../knowledge/kernel/object_lifetime/kref/P27_父子桥接与非拥有链表模板.md#27.1_一条关系对应几份引用)，完整模块核对创建关门、最终摘链、用户份额及父桥接，八组宿主与ARM通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.128_B04bm父子桥接与最终摘链)保留边界。清单653项：246 validated、389 pending、18 supporting_pending；继续P13文件持有，P13仍pending。

B04bn完成[P28文件实例持有](../../knowledge/kernel/object_lifetime/kref/P28_文件实例与私有对象持有模板.md#28.1_计数单位是文件实例)，完整misc模块与C用户程序核对dup、独立open、关闭与失败回滚，八组宿主和ARM通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.129_B04bn文件持有与打开交付)记录真实VFS未执行边界。清单654项：247 validated、389 pending、18 supporting_pending；继续P13引用封装，P13仍pending。

B04bo完成[P29引用封装](../../knowledge/kernel/object_lifetime/kref/P29_引用封装与调试责任模板.md#29.1_接口先交代谁拥有哪一份)，完整模块核对输入契约、单次求值、槽位转交与日志边界，六组宿主和ARM通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.130_B04bo引用封装与调试责任)记录未验证并发边界。清单655项：248 validated、389 pending、18 supporting_pending；继续P13状态机，P13仍pending。

B04bp完成[P30状态接纳](../../knowledge/kernel/object_lifetime/kref/P30_状态观察与活动接纳模板.md#30.1_LIVE不是一张永久通行证)，十条C顺序路径分离存储、索引、业务、活动和排空事件；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.131_B04bp状态观察与活动接纳)记录模型及真实同步边界。清单656项：249 validated、389 pending、18 supporting_pending；继续P13收尾约定，P13仍pending。

B04bq完成[P31工程契约](../../knowledge/kernel/object_lifetime/kref/P31_接口契约与退出审查模板.md#31.1_把成功和失败分别写进注释)及P13全部模板和章末审查，按实际前提纠正RCU、异步、文件、状态、回收与退出总表；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.132_B04bq工程契约与P13收束)记录复用证据边界。清单657项：251 validated、388 pending、18 supporting_pending；继续P14源码阅读实验与P15章末单元，全仓仍未完成。

B04br整理kref首页、Atlas及专题交付段的累计长链，31篇章节仍由大纲直接链接，P16～P31依赖表保留；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.133_B04br读者导航与批次记录分工)保存核对范围。清单仍为657项、251 validated、388 pending、18 supporting_pending；下一批继续P14。

B04bs完成P14准备及前两组实验，新增[P32基础引用与源码对照](../../knowledge/kernel/object_lifetime/kref/P32_基础引用与源码对照实验.md#32.1_先分清读哪份源码和运行哪个内核)，完整模块六条宿主与ARM通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.134_B04bs基础引用与源码对照)明确顺序/并发和源码/运行身份。清单658项：252 validated、388 pending、18 supporting_pending；P14仍pending，继续引用错误实验。

B04bt完成P14的14.4错误实验，新增[P33缺失与未归还责任](../../knowledge/kernel/object_lifetime/kref/P33_缺失引用与未归还责任实验.md#33.1_先确定删除的是哪一份)，十一条宿主C轨迹区分责任错误、剩余份额与证据不足；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.135_B04bt缺失引用与未归还责任)保留真实内核未执行边界。清单659项：253 validated、388 pending、18 supporting_pending；P14继续14.5查找与交付，仍pending。

B04bu完成P14的14.5.1/14.5.2，新增[P34查找窗口与条件取得](../../knowledge/kernel/object_lifetime/kref/P34_查找窗口与条件取得实验.md#34.1_先确定表是否拥有引用)，区分表份额、临时地址保护与业务状态；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.136_B04bu查找窗口与条件取得)记录重跑证据。清单660项：254 validated、388 pending、18 supporting_pending；P14仍pending，下一项14.5.3工作交付。

B04bv完成P14的14.5.3，新增[P35工作交付与关闭窗口](../../knowledge/kernel/object_lifetime/kref/P35_工作交付与关闭窗口实验.md#35.1_候选份额不等于已经交付)，25条或组宿主检查覆盖顺序变化、取消及关门；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.137_B04bv工作交付与关闭实验)保留替身与真实目标边界。清单661项：255 validated、388 pending、18 supporting_pending；P14仍pending，继续14.6。

B04bw完成P14的14.6.1，新增[P36RCU退休顺序实验](../../knowledge/kernel/object_lifetime/kref/P36_RCU查找与退休顺序实验.md#36.1_归零与旧读者退出是两份证据)，四模型与八组宿主检查比较归零和旧读者退出；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.138_B04bwRCU退休顺序实验)保留固定来源与未运行边界。清单662项：256 validated、388 pending、18 supporting_pending；P14继续14.6.2动态工具，仍pending。

B04bx完成P14的14.6.2，新增[P37完整KASAN实验](../../knowledge/kernel/object_lifetime/kref/P37_KASAN释放后访问实验.md#37.1_先建立检查器证据的前提)与固定配置导读，宿主正确/失败/拒绝五路径和非KASAN ARM前端通过，实际UAF未执行；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.139_B04bxKASAN释放后访问实验)记录证据。清单664项：258 validated、388 pending、18 supporting_pending；P14继续字段竞争实验，仍pending。

B04by完成P14的14.6.3，新增[P38字段更新与KCSAN](../../knowledge/kernel/object_lifetime/kref/P38_字段更新与KCSAN实验.md#38.1_两个有效使用者怎样丢掉一次更新)，三条真实C++并发对照与十二组内核宿主协议通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.140_B04by字段更新与KCSAN实验)保留动态检测未执行边界。清单665项：259 validated、388 pending、18 supporting_pending；P14继续Lockdep实验，仍pending。

B04bz完成P14的14.6.4，新增[P39最后归还与Lockdep](../../knowledge/kernel/object_lifetime/kref/P39_最后归还与Lockdep实验.md#39.1_先把一条隐含依赖画出来)，三种归还模式、十四组宿主协议与ARM前端通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.141_B04bz最后归还与锁依赖实验)保留目标诊断未运行边界。清单666项：260 validated、388 pending、18 supporting_pending；P14继续14.7误用实验，仍pending。

B04ca完成P14的14.7，新增[P40多归还与失效窗口](../../knowledge/kernel/object_lifetime/kref/P40_多归还与失效窗口实验.md#40.1_计数为正仍可能归还了别人的份额)，五条C模型、三条固定引用对照和六组表协议通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.142_B04ca误用窗口与引用异常实验)保留真实故障未执行边界。清单667项：261 validated、388 pending、18 supporting_pending；P14继续14.8旧用户与父子关系，仍pending。

B04cb完成P14的14.8至14.12并冷读全章桥接，复用P27/P30完整程序，重跑十八条或组适用检查，纠正虚构观测与过度概括；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.143_B04cb实验路线收束)记录未运行边界。清单667项：262 validated、387 pending、18 supporting_pending；P14作者审查完成，继续P15，人工评审状态未变。

B04cc重构P15的15.1至15.3基础六题，补齐地址/正计数、借用/独立拥有及最后归还边界，六组既有基础模块宿主检查通过；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.144_B04cc基础验收与接口前提)记录范围。清单仍667项：262 validated、387 pending、18 supporting_pending；P15继续15.4场景验收，仍pending。

B04cd完成P15的15.4场景四题，二十四组既有模块宿主协议重验，修正状态快照、重复撤下、借用及RCU回收绝对化结论；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.145_B04cd组合场景验收)保留实际运行边界。清单仍667项：262 validated、387 pending、18 supporting_pending；P15继续15.5框架与错误，仍pending。

B04ce完成P15的15.5和15.6，保留十一至十八项验收及十类错误，纠正框架关系、固定退出顺序和无条件代码形态判定；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.146_B04ce框架与工程验收)记录21条或组适用检查。清单667项262 validated、387 pending、18 supporting_pending；P15继续15.7至结尾，仍pending。

B04cf完成P15最后问答、实际表模板、总图与六级自测，六组表协议重验；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.147_B04cf最终验收收束)记录全章审查和入口同步。清单667项：263 validated、386 pending、18 supporting_pending；P15作者validated，继续专题大纲及相邻生命周期材料。

B04cg完成[kref大纲](../../knowledge/kernel/object_lifetime/kref/大纲.md#1.1_沿请求的使用期限组织阅读)全篇冷读与真实依赖导航，保留40章入口并纠正过时边界概括；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.148_B04cg专题阅读路线收束)记录逐层核对。清单667项：264 validated、385 pending、18 supporting_pending；继续devres与生命周期集成，非全仓完成。

B04ch建立[devres资源账本](../../knowledge/kernel/object_lifetime/devres/P01_从失败回滚到设备资源账本.md#1.1_从两条退出路径提取同一份责任)、核心API和固定源码分组/action证据；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.149_B04ch资源账本与分组回滚)记录六条C路径及边界。新增七项后清单674项：271 validated、385 pending、18 supporting_pending；API子系统条目和旧机制讨论尚待逐单元审查，不算整个devres完成。

B04ci核对[内存、映射、GPIO和IRQ参考](../../knowledge/kernel/object_lifetime/devres/devres_API说明.md#2.2_内存与字符串)，修正NULL/错误指针、零大小、可选缺席及清理责任；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.150_B04ci资源族返回与退出契约)保留11条包装与14项类型证据。清单676项：273 validated、385 pending、18 supporting_pending；API与旧讨论仍pending，继续2.6时钟等资源族。

B04cj完成[devres API查询](../../knowledge/kernel/object_lifetime/devres/devres_API说明.md#2.6_时钟%28Common_Clock_Framework%29)余下资源族及全页回看，纠正启停、optional、DMA与thermal边界；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.151_B04cj句柄启停与接口查询收束)记录六条时钟包装及21项类型验证。清单678项：276 validated、384 pending、18 supporting_pending；继续旧设备管理讨论与生命周期集成，非全仓完成。

B04ck完成[旧讨论内核侧两章](../../knowledge/kernel/object_lifetime/devres/P02_托管资源与使用者退出.md#2.3_让中断退出早于时钟和内存结束)，以七条C事件轨迹区分退出责任与中途失效；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.152_B04ck内核侧退出依赖)保留源码、人工提问和未执行项。清单仍678项：276 validated、384 pending、18 supporting_pending；整篇未完成，继续用户态设备管理及跨层案例。

B04cl完成[用户态设备策略](../../knowledge/system_software/P01_设备事件与用户态策略.md#1.1_定义与分层位置)，区分U0～U4及udev/mdev版本、匹配与链接语义；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.153_B04cl用户态策略与版本边界)保留来源与目标未执行边界。清单678项：276 validated、384 pending、18 supporting_pending；继续第4章跨层实例及附录收束，旧讨论仍pending。

B04cm完成[跨层案例](../../knowledge/kernel/object_lifetime/devres/P03_驱动资源与用户态访问的协作.md#3.4_用同一个只读设备追踪发布和打开)与接口查询收束，并完整拆出[P02退出](../../knowledge/kernel/object_lifetime/devres/P02_托管资源与使用者退出.md#2.3_让中断退出早于时钟和内存结束)和[系统软件策略](../../knowledge/system_software/P01_设备事件与用户态策略.md#1.1_定义与分层位置)；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.154_B04cm跨层案例与正文职责拆分)保存守恒、证据和目标未运行边界。清单680项：279 validated、383 pending、18 supporting_pending；旧讨论各单元作者审查完成，继续生命周期集成。

B04cn完成[生命周期集成](../../knowledge/kernel/object_lifetime/integration/P01_kobject_device_devres_kref_生命周期集成.md#1.9_用六条轨迹串起组合退出)与[阅读大纲](../../knowledge/kernel/object_lifetime/integration/大纲.md#1.1_从单项机制到组合退出)，六条C组合轨迹区分存储、业务接纳、资源与桥接；[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.155_B04cn生命周期组合退出)保留真实同步及目标未执行边界。清单680项：281 validated、381 pending、18 supporting_pending；继续按清单检查B04余项及B05先修，不将全仓标为完成。

B05a新增[执行路径先修](../../knowledge/kernel/synchronization_and_asynchrony/P01_同一对象的多条执行路径.md#1.1_先把一次加一拆开)，完成总纲的因果阅读地图；纠正锁资料四处当前配置断言。清单681项：283 validated、380 pending、18 supporting_pending；新增材料不代表原125篇机制正文已经完成，下一项内存顺序入门。验证与未执行项见[工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.156_B05a执行路径与上下文先修)。

B05b完成[内存顺序入门](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P01_READ_WRITE_ONCE_与_SMP_内存顺序原语.md#1.2.1_从准备到使用的四个阶段)，保留原九节责任，以完整C++17一次发布补齐状态、顺序和寿命推导；100轮宿主运行不作Linux模型或硬件证明。清单681项284 validated、379 pending、18 supporting_pending；下一项P02编译器访问及其既有实验Python驱动替换，记录见[B05b](../../governance/migration/repository_textbook_refactor.md#1.4.157_B05b消息发布与原语边界)。

B05c完成[P02编译器访问](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P02_编译器共享访问与READ_WRITE_ONCE.md#2.3.1_完整编译材料)及实验入口，七函数C材料配Bash编译驱动，删除该实验非必要Python依赖；新记录保留真实GCC/Clang目标，历史结果未改。清单682项287 validated、377 pending、18 supporting_pending；下一项P03屏障方向与配置边界，见[B05c](../../governance/migration/repository_textbook_refactor.md#1.4.158_B05c编译器访问与实验驱动)。

B05d完成[P03屏障方向与顺序域](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P03_Linux_SMP屏障与顺序域.md#3.5.2_运行完整方向实验)，教学模型与单边练习经C严格编译执行；Linux形式模型与目标运行仍未执行。清单682项288 validated、376 pending、18 supporting_pending；下一项P04发布协议及代际复用，见[B05d](../../governance/migration/repository_textbook_refactor.md#1.4.159_B05d屏障方向与顺序域)。

B05e完成[P04发布与反向归还](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P04_release_acquire_发布协议.md#4.6.1_让消费者也成为一次发布者)，完整标准C++17单槽协议运行一万轮，消费前后两条顺序链与对象寿命分别解释。清单682项289 validated、375 pending、18 supporting_pending；下一项P05依赖与指针取得，详见[B05e](../../governance/migration/repository_textbook_refactor.md#1.4.160_B05e发布取得与单槽交还)。

B05f完成[P05依赖与指针取得](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P05_数据依赖_控制依赖与RCU取得.md#5.3.1_完整数据流观察材料)，区分地址来源、控制流、RCU检查与寿命；五函数C通过两编译器O2生成与人工追踪，保留两工具链差异。清单682项290 validated、374 pending、18 supporting_pending；下一项P06原子更新与条件失败，见[B05f](../../governance/migration/repository_textbook_refactor.md#1.4.161_B05f依赖与RCU取得边界)。

B05g完成[P06原子更新与条件失败](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P06_原子RMW_顺序后缀与条件成功.md#6.7.2_运行完整的标准原子交接程序)，四工作者完整C++实际运行40,000次更新、错误0，单线程反例演示期望值重用的错误资格判定；固定atomic文档与原始副本一致。清单682项291 validated、373 pending、18 supporting_pending；继续P07锁与隐式顺序，见[B05g](../../governance/migration/repository_textbook_refactor.md#1.4.162_B05g原子更新与条件失败)。

B05h完成[P07隐式顺序与登记空窗](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P07_锁_调度_中断与隐式顺序.md#7.7.2_用完整C模型找到登记空窗)，十种C交错对比丢唤醒窗口，明确schedule、两种wake和载荷发布各自保证；校正等待专题混入的bookmark版本事实。清单682项292 validated、372 pending、18 supporting_pending；继续P08事件关系，见[B05h](../../governance/migration/repository_textbook_refactor.md#1.4.163_B05h隐式顺序与登记空窗)。

B05i完成[P08事件与关系](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P08_LKMM事件_关系与一致性判定.md#8.4.1_为MP坏结果找到真实的回边)，用完整MP输入、A～D编号和固定prop/hb推导替换含糊顺序环，C子图严格编译运行四组合；清单682项293 validated、371 pending、18 supporting_pending。继续P09实际工具流程，见[B05i](../../governance/migration/repository_textbook_refactor.md#1.4.164_B05i候选来源与模型关系)。

B05j完成[P09实验流程](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P09_Litmus_形式验证与硬件实验.md#9.4.1_一次运行怎样留下可复查证据)和[LKMM实验README](../../labs/kernel/memory_ordering/P02_LKMM_Litmus_消息传递与屏障/README.md#1.5_运行全部测试)，替换Python驱动，八项预期转TSV，16项隔离协议检查通过而真实herd7未执行。清单682项295 validated、369 pending、18 supporting_pending；继续P10子系统边界，见[B05j](../../governance/migration/repository_textbook_refactor.md#1.4.165_B05j模型实验与驱动证据)。

B05k完成[P10诊断参考](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/P10_子系统边界_误用诊断与选型.md#10.1.1_有发布取得为什么仍会拼出两轮字段)及[内存顺序大纲](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/memory_ordering/大纲.md#1.2_递进阅读路线)，区分跨轮覆盖、长期持有、设备门铃与完成，十章知识主线作者审查收束但版本导读仍pending。清单682项297 validated、367 pending、18 supporting_pending；继续内存顺序版本导读，见[B05k](../../governance/migration/repository_textbook_refactor.md#1.4.166_B05k子系统边界与阅读路线收束)。

B05l新增[单次访问模块导读](../../research/source_reading/memory_ordering/navigation/P02_单次访问与类型边界导读.md#2.1_从一个读取现场进入头文件)及[rwonce唯一实现](../../research/source_reading/memory_ordering/source_explanations/include/asm-generic/rwonce.h.md#1.1_沿读取现场核对实现)，源码总索引迁入navigation并同步真实调用方。清单684项299 validated、367 pending、18 supporting_pending；总索引的屏障与模型部分仍pending，下一项按固定模型继续展开。见[B05l工作记录](../../governance/migration/repository_textbook_refactor.md#1.4.167_B05l单次访问模块与唯一实现)。

B05m完成[公共SMP屏障配置模块](../../research/source_reading/memory_ordering/navigation/P03_SMP屏障的配置与调用层次.md#3.1_同一个调用为什么走两条路径)与[三种入口唯一实现](../../research/source_reading/memory_ordering/source_explanations/include/asm-generic/barrier.h.md#1.1_从公共调用找到真正执行的分支)，八组宿主替身路径区分UP/SMP、公共覆盖与内部覆盖，未执行目标顺序验证。清单686项301 validated、367 pending、18 supporting_pending；源总索引仍pending，继续发布取得与辅助原语。见[B05m记录](../../governance/migration/repository_textbook_refactor.md#1.4.168_B05m公共屏障配置与检测边界)。

B05n完成[发布取得源码模块](../../research/source_reading/memory_ordering/navigation/P04_发布取得的访问与配置导读.md#4.1_把屏障绑定到一次访问)并扩展[barrier唯一实现](../../research/source_reading/memory_ordering/source_explanations/include/asm-generic/barrier.h.md#1.6_发布取得的内部回退)，七定义与固定源码一致，八配置组合的节选/完整头对照及求值、保存值、类型门槛检查通过。清单687项302 validated、367 pending、18 supporting_pending；源码总索引仍pending，继续store_mb与atomic辅助。见[B05n记录](../../governance/migration/repository_textbook_refactor.md#1.4.169_B05n发布取得与类型求值边界)。

B05o完成[存储后屏障与原子强化模块](../../research/source_reading/memory_ordering/navigation/P05_存储后屏障与原子强化导读.md#5.1_屏障位于写前还是写后)及[九项唯一实现](../../research/source_reading/memory_ordering/source_explanations/include/asm-generic/barrier.h.md#1.9_存储后屏障与atomic辅助的内部回退)，十组节选/完整头配置对照通过，分开顺序方向、RMW适用性及间隙访问。清单688项303 validated、367 pending、18 supporting_pending；源码总索引仍pending，继续条件加载与架构边界。见[B05o记录](../../governance/migration/repository_textbook_refactor.md#1.4.170_B05o存储后屏障与原子强化)。

B05p完成[条件加载模块](../../research/source_reading/memory_ordering/navigation/P06_条件加载与控制依赖导读.md#6.1_一次取得还不能等待条件成立)与[三项唯一实现](../../research/source_reading/memory_ordering/source_explanations/include/asm-generic/barrier.h.md#1.12_条件加载与控制依赖补强)，核对一次指针求值、每轮VAL、退出后补强与保存返回值，二十四组节选/固定头检查区分宏返回与夹具停止。清单689项304 validated、367 pending、18 supporting_pending；版本总索引仍pending，继续ARM与其他顺序域边界。见[B05p记录](../../governance/migration/repository_textbook_refactor.md#1.4.171_B05p条件加载与退出样本)。

B05q完成[ARM配置模块](../../research/source_reading/memory_ordering/navigation/P07_ARM屏障与配置边界导读.md#7.1_单核为什么仍需要设备方向的顺序)及两份唯一实现，十六组ARMv7交叉编译与十六组宿主回调检查区分CPU、DMA和平台补充路径。清单692项307 validated、367 pending、18 supporting_pending；总索引仍pending，下一项模型定义与公理阅读。见[B05q记录](../../governance/migration/repository_textbook_refactor.md#1.4.172_B05qARM映射与平台补充)。

B05r重写总导读的[模型输入单元](../../research/source_reading/memory_ordering/navigation/P08_LKMM输入_分类与工具配置.md#8.1.1_用一次发布示例核对地址和标签)与工具配置解释，用完整MP材料区分共享地址、局部结果、事件标签和候选谓词。静态匹配输入及固定定义，不冒充herd7结果；总导读仍pending，692项中307 validated、367 pending、18 supporting_pending不变。后续继续bell/cat/lock模型，见[B05r记录](../../governance/migration/repository_textbook_refactor.md#1.4.173_B05r模型输入与配置边界)。

B05s完成[bell分类与读侧配对单元](../../research/source_reading/memory_ordering/navigation/P08_LKMM输入_分类与工具配置.md#8.2_linux_kernel_bell_给事件分类)，补足类别/标签、嵌套匹配、SRCU数据流及Marked边界。cat公理与锁模型尚待处理，总导读仍pending；清单692项、307 validated、385项待办不变。见[B05s记录](../../governance/migration/repository_textbook_refactor.md#1.4.174_B05s事件分类与读侧配对)。

B05t完成[公理检查](../../research/source_reading/memory_ordering/navigation/P09_LKMM公理_锁关系与验证边界.md#9.1.1_先问候选执行违反了哪一种约束)和[锁候选关系](../../research/source_reading/memory_ordering/navigation/P09_LKMM公理_锁关系与验证边界.md#9.2.1_从取得成功与观察失败分开读)正文，区别原子性、顺序、传播、诊断及加锁资格。总导读的模型单元已逐步展开，下一步按阅读职责整理模块并做整体收束；清单仍692项307 validated、385项待办。见[B05t记录](../../governance/migration/repository_textbook_refactor.md#1.4.175_B05t公理检查与锁候选关系)。

B05u完成内存顺序版本总导读收束，模型内容完整迁入[输入模块](../../research/source_reading/memory_ordering/navigation/P08_LKMM输入_分类与工具配置.md#8.1_linux_kernel_def_把原语翻译成事件)和[关系模块](../../research/source_reading/memory_ordering/navigation/P09_LKMM公理_锁关系与验证边界.md#9.1_linux_kernel_cat_怎样组织公理)，保留总索引各阅读入口。清单694项310 validated、366 pending、18 supporting_pending，剩余384项；不等于全仓完成。见[B05u记录](../../governance/migration/repository_textbook_refactor.md#1.4.176_B05u模型模块与总导读收束)。

B05v完成[MMIO正文](../../knowledge/kernel/io_model/mmio/P01_MMIO_访问顺序与屏障.md#1.1_先区分三种顺序问题)与[因果阅读大纲](../../knowledge/kernel/io_model/mmio/大纲.md)，校正默认映射契约及同锁写顺序，完整C模型经双编译器运行。清单694项312 validated、364 pending、18 supporting_pending，剩余382项；下一项DMA映射和所有权。见[B05v记录](../../governance/migration/repository_textbook_refactor.md#1.4.177_B05vMMIO顺序与业务完成)。

B05w完成[DMA交接单元](../../knowledge/kernel/io_model/dma/P01_DMA_映射同步与门铃顺序.md#1.5_streaming_映射的所有权状态机)，纠正FROM_DEVICE缓冲CPU写入，解释映射失败、设备完成与同步的不同条件。DMA全章保持pending，继续地址、分配与SG单元；清单剩余382项不变。见[B05w记录](../../governance/migration/repository_textbook_refactor.md#1.4.178_B05wDMA交接与方向修正)。

B05x完成[DMA正文及SG模型](../../knowledge/kernel/io_model/dma/P01_DMA_映射同步与门铃顺序.md#1.7.1_用C核对两套计数)和[阅读大纲](../../knowledge/kernel/io_model/dma/大纲.md)，按固定文档补足地址、分配与终止边界。清单694项314 validated、362 pending、18 supporting_pending，剩余380项；继续其他I/O与通知专题。见[B05x记录](../../governance/migration/repository_textbook_refactor.md#1.4.179_B05xDMA地址SG与终止边界)。

B05y完成[poll与epoll三章及大纲](../../knowledge/kernel/io_model/blocking_io/大纲.md)，把临时登记、持久候选、触发模式与负载选择分开；新增固定源码阅读索引。清单698项319 validated、361 pending、18 supporting_pending，剩余379项。Linux管道实验未运行，下一批继续等待与通知依赖。见[B05y记录](../../governance/migration/repository_textbook_refactor.md#1.4.180_B05ypoll与epoll状态和选择)。

B05z完成[等待队列应用协议](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P01_等待队列.md)与[条件等待状态机](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P03_条件等待的统一状态机.md)，统一条件和消费的同步，区分循环与退出清理；相关大纲与源码导航同步。清单698项321 validated、359 pending、18 supporting_pending，剩余377项，继续完成量与等待源码批次。见[B05z记录](../../governance/migration/repository_textbook_refactor.md#1.4.181_B05z等待协议与四个窗口)。

B05aa完成[完成量与C令牌实验](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P02_completion_完成量.md)、[令牌调用链](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P06_completion令牌状态与调用链.md)和[swait与退出选择](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P07_swait生命周期调试与选型.md)，补足串轮反例、取消与完成依赖、两类广播边界。698项324 validated、356 pending、18 supporting_pending，剩余374项；继续wait_event、独占及版本化源码。见[B05aa记录](../../governance/migration/repository_textbook_refactor.md#1.4.182_B05aa完成量轮次与swait边界)。

B05ab完成[等待调用链](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P04_wait_event入队与唤醒调用链.md)、[独占扫描C模型](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/P05_独占等待批量唤醒与公平性.md)及[因果大纲](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/waiting_notification/大纲.md)。等待知识侧七章和大纲完成本轮作者审查，五篇版本化源码仍继续独立处理。698项327 validated、353 pending、18 supporting_pending，剩余371项。见[B05ab记录](../../governance/migration/repository_textbook_refactor.md#1.4.183_B05ab等待宏与独占扫描)。

B05ac完成[普通等待源码模块](../../research/source_reading/waiting_notification/navigation/P02_Linux_6.12_普通等待队列模块源码概念导读.md#2.2.1_队列头与栈上entry)及按上游位置组织的wait.h/wait.c实现，补齐真实分支与正常/信号时序，9块源码静态比对通过。699项330 validated、351 pending、18 supporting_pending，剩余369项；继续completion源码与总索引。见[B05ac记录](../../governance/migration/repository_textbook_refactor.md#1.4.184_B05ac普通等待源码分层)。

B05ad完成[completion源码模块](../../research/source_reading/waiting_notification/navigation/P03_Linux_6.12_completion模块源码概念导读.md#3.2_状态所有权)、头文件与C实现和总索引，补足try消费与done观察边界，11块固定源码比对通过。700项334 validated、348 pending、18 supporting_pending，剩余366项；继续seqcount一致快照专题。见[B05ad记录](../../governance/migration/repository_textbook_refactor.md#1.4.185_B05ad完成量源码与总索引)。

B05ae完成[seqcount入门](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P01_seqcount_seqlock_读重试快照机制.md)与[一致快照证明](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P02_一致快照的证明模型.md)，补初始化及局部副本交付，完整C模型双编译器确认35/70条交错的接受边界。700项336 validated、346 pending、18 supporting_pending，剩余364项；继续读写路径、latch及关联锁。见[B05ae记录](../../governance/migration/repository_textbook_refactor.md#1.4.186_B05ae一致快照入门与证明)。

B05af完成[读写顺序及raw差异](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P03_seqcount读写路径与内存顺序.md)与[latch双副本](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P04_seqcount_latch双副本状态机.md)，210条C交错揭示最低位验证错收21条候选。700项338 validated、344 pending、18 supporting_pending，剩余362项；继续关联锁、生命周期及源码独立审查。见[B05af记录](../../governance/migration/repository_textbook_refactor.md#1.4.187_B05af读写顺序与latch双副本)。

B05ag完成[关联锁进展](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P05_关联锁变体与实时性边界.md)、[寿命与回绕选择](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/sequence_counters/P06_生命周期误用诊断与选型.md)及六章大纲，双编译器运行8位完整回绕反例。700项341 validated、341 pending、18 supporting_pending，剩余359项；继续三篇版本化源码的独立审查。见[B05ag记录](../../governance/migration/repository_textbook_refactor.md#1.4.188_B05ag关联锁进展与快照选型)。

B05ah完成[序列计数源码阅读链](../../research/source_reading/sequence_counters/navigation/P01_Linux_6.12_序列计数器源码总阅读索引.md#1.4_阅读入口)，按两份上游头文件补齐42块真实实现及模块状态协作。701项345 validated、338 pending、18 supporting_pending，剩余356项；继续锁专题，目标配置及运行仍未验证。见[B05ah记录](../../governance/migration/repository_textbook_refactor.md#1.4.189_B05ah序列计数源码兑现)。

B05ai完成[锁统一周期](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P03_锁的统一状态与通信周期.md)，分开架构自旋事件与任务唤醒，用具体交错解释可运行不等于取得锁。701项346 validated、337 pending、18 supporting_pending，剩余355项；继续自旋入口和实现边界。见[B05ai记录](../../governance/migration/repository_textbook_refactor.md#1.4.190_B05ai锁周期与两类等待通信)。

B05aj完成[自旋入门](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P01_自旋锁.md)，以完整采样辅助代码推导互斥、本地IRQ重入与RT差异。701项347 validated、336 pending、18 supporting_pending，剩余354项；内核实例未编译运行，继续P04实现边界。见[B05aj记录](../../governance/migration/repository_textbook_refactor.md#1.4.191_B05aj自旋入门与中断重入)。

B05ak完成[自旋实现边界](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P04_spinlock实现与上下文边界.md)，领号推导、ARM状态地址与事件复查落实到统一阶段，C模型双编译器通过。701项348 validated、335 pending、18 supporting_pending，剩余353项；继续互斥与读写信号量。见[B05ak记录](../../governance/migration/repository_textbook_refactor.md#1.4.192_B05ak票号自旋与事件通信)。

B05al完成[可睡锁入门](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P02_互斥锁与读写信号量.md)，以完整配置辅助代码建立获取失败、重新验证、拆锁状态与解锁寿命。701项349 validated、334 pending、18 supporting_pending，剩余352项；目标实例未运行，继续mutex/rwsem慢路径。见[B05al记录](../../governance/migration/repository_textbook_refactor.md#1.4.193_B05al可睡互斥与读改写窗口)。

B05am完成[mutex慢路径](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P05_mutex慢路径与所有权交接.md)，修正交接请求/接收、队首自旋例外及配置边界，补取消与pickup先后。701项350 validated、333 pending、18 supporting_pending，剩余351项；继续rwsem。见[B05am记录](../../governance/migration/repository_textbook_refactor.md#1.4.194_B05am互斥交接与取消顺序)。

B05an完成[rwsem汇聚](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P06_rwsem读写汇聚与唤醒.md)，纠正读批次范围与写者唤醒含义，补两遍预授份额和取消复查。701项351 validated、332 pending、18 supporting_pending，剩余350项；继续实时边界与锁大纲。见[B05an记录](../../governance/migration/repository_textbook_refactor.md#1.4.195_B05an读写汇聚与预授份额)。

B05ao完成[实时与寿命收束](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/P07_PREEMPT_RT生命周期与选型.md)及[锁阅读大纲](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/locks/大纲.md)，七章知识侧完成作者审查，源码层继续独立推进。701项353 validated、330 pending、18 supporting_pending，剩余348项。见[B05ao记录](../../governance/migration/repository_textbook_refactor.md#1.4.196_B05ao实时边界与锁阅读收束)。

B05ap完成[自旋模块导读](../../research/source_reading/locking/navigation/P02_Linux_6.12_spinlock模块源码概念导读.md)，补地址链、中间包装和配置选择，具体实现层继续推进。701项354 validated、329 pending、18 supporting_pending，剩余347项。见[B05ap记录](../../governance/migration/repository_textbook_refactor.md#1.4.197_B05ap自旋模块的配置阅读)。

B05aq完成[普通锁包装](../../research/source_reading/locking/source_explanations/include/linux/spinlock.h.md)与[类型配置](../../research/source_reading/locking/source_explanations/include/linux/spinlock_types.h.md)分层，18个真实源码单元静态匹配。新增一项后702项356 validated、328 pending、18 supporting_pending，剩余346项；继续深层API与其余锁实现。见[B05aq记录](../../governance/migration/repository_textbook_refactor.md#1.4.198_B05aq自旋类型与包装分层)。

B05ar补齐[常规raw API](../../research/source_reading/locking/source_explanations/include/linux/spinlock_api_smp.h.md)，五个完整函数静态匹配，解释功能与检查事件及try失败恢复。新增一项后703项357 validated、328 pending、18 supporting_pending，剩余346项；继续架构与其余锁实现。见[B05ar记录](../../governance/migration/repository_textbook_refactor.md#1.4.199_B05ar通用raw获取与恢复)。

B05as补齐[ARM票号与事件实现](../../research/source_reading/locking/source_explanations/arch/arm/include/asm/spinlock.h.md)，三个完整函数静态匹配并解释操作数与等待复查。704项358 validated、328 pending、18 supporting_pending，剩余346项；继续mutex实现。见[B05as记录](../../governance/migration/repository_textbook_refactor.md#1.4.200_B05as架构票号与事件实现)。

B05at完成[mutex真实实现](../../research/source_reading/locking/source_explanations/kernel/locking/mutex.c.md)，替换错误骨架，11个完整函数匹配固定源码，补交接/取消周期和寿命边界。704项359 validated、327 pending、18 supporting_pending，剩余345项；继续rwsem实现及模块独立审查。见[B05at记录](../../governance/migration/repository_textbook_refactor.md#1.4.201_B05at互斥真实交接与取消)。

B05au补齐[rwsem对象与观察](../../research/source_reading/locking/source_explanations/include/linux/rwsem.h.md)，两种完整类型与六个观察断言函数核对固定源码，区分共享状态与当前任务持锁证据。新增一项后705项360 validated、327 pending、18 supporting_pending，剩余345项；rwsem慢路径和模块仍待完成。见[B05au记录](../../governance/migration/repository_textbook_refactor.md#1.4.202_B05au读写锁对象与观察)。

B05av完成[rwsem慢路径实现](../../research/source_reading/locking/source_explanations/kernel/locking/rwsem.c.md)，三种类型与八个完整函数取代省略骨架，补预授、接收、写竞争与信号取消。705项361 validated、326 pending、18 supporting_pending，剩余344项；继续模块导读与总索引。见[B05av记录](../../governance/migration/repository_textbook_refactor.md#1.4.203_B05av读写预授与取消)。

B05aw完成[可睡锁模块](../../research/source_reading/locking/navigation/P03_Linux_6.12_mutex与rwsem模块源码概念导读.md)与[总索引](../../research/source_reading/locking/navigation/P01_Linux_6.12_锁源码总阅读索引.md)，补状态地址、完整阶段和两类授予阅读链。705项363 validated、324 pending、18 supporting_pending，剩余342项；现有锁知识/源码单元完成作者审查，继续全仓其他机制。见[B05aw记录](../../governance/migration/repository_textbook_refactor.md#1.4.204_B05aw可睡锁模块与索引收束)。

B05ax完成[Lockdep问题入口](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P01_为什么需要_Lockdep.md)的冷读修复，保留已有因果链，补初始化、统一锁序修复与交错练习。705项364 validated、323 pending、18 supporting_pending，剩余341项；继续抽象模型，未执行内核实验。见[B05ax记录](../../governance/migration/repository_textbook_refactor.md#1.4.205_B05ax锁验证问题入口)。

B05ay完成[检查抽象模型](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P02_Lockdep_抽象模型与证明边界.md)，补具体状态地址、阶段先后与两类失败的账本练习。705项365 validated、322 pending、18 supporting_pending，剩余340项；继续身份与锁类，未执行目标实验。见[B05ay记录](../../governance/migration/repository_textbook_refactor.md#1.4.206_B05ay检查与功能失败分层)。

B05az完成[身份与层级](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P03_锁实例_锁类_key与subclass.md)，补可执行C身份实验、查询边界和两层拓扑的寿命前提。705项366 validated、321 pending、18 supporting_pending，剩余339项；继续持锁账本周期。见[B05az记录](../../governance/migration/repository_textbook_refactor.md#1.4.207_B05az身份实验与层级前提)。

B05ba完成[持锁账本闭环](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P04_持锁账本_依赖图与状态闭环.md)，修正正式记录回退与双提交顺序，补非栈顶重建边界。705项367 validated、320 pending、18 supporting_pending，剩余338项；继续规则模型，未执行目标测试。见[B05ba记录](../../governance/migration/repository_textbook_refactor.md#1.4.208_B05ba当前账本提交与回退)。

B05bb完成[依赖环与IRQ规则](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P05_递归_依赖环_IRQ与读写规则.md)，补间接中断闭包和递归读不阻塞反例。705项368 validated、319 pending、18 supporting_pending，剩余337项；继续查询接入，未执行目标实验。见[B05bb记录](../../governance/migration/repository_textbook_refactor.md#1.4.209_B05bb强路径与IRQ闭包)。

B05bc完成[查询与pin接入](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P06_查询_断言_pin与自定义原语接入.md)，补三态布尔陷阱、pin连续性图和诊断边界。705项369 validated、318 pending、18 supporting_pending，剩余336项；继续RCU适配，未执行目标实验。见[B05bc记录](../../governance/migration/repository_textbook_refactor.md#1.4.210_B05bc查询三态与pin连续性)。

B05bd完成[RCU检查适配](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P07_RCU与子系统检查适配.md)，补对象逃逸时序、查询退化与告警条件边界。705项370 validated、317 pending、18 supporting_pending，剩余335项；继续配置与实验，未执行目标内核测试。见[B05bd记录](../../governance/migration/repository_textbook_refactor.md#1.4.211_B05bd读侧诊断与对象逃逸)。

B05be完成[配置与实验章节](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P08_配置_亲手实验与报告解读.md)，补运行标记、局部账本时序与保留操作的修复对照。705项371 validated、316 pending、18 supporting_pending，剩余334项；继续成本与工程边界，未编译或加载目标模块。见[B05be记录](../../governance/migration/repository_textbook_refactor.md#1.4.212_B05be实验路径与修复对照)。

B05bf完成[成本与工程边界](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/P09_成本_覆盖边界与工程选择.md)及[大纲](../../knowledge/kernel/synchronization_and_asynchrony/synchronization/lockdep/大纲.md)审查，补缓存成本与容量反例。705项373 validated、314 pending、18 supporting_pending，剩余332项；Lockdep九章与大纲完成作者审查，继续源码模块与实验。见[B05bf记录](../../governance/migration/repository_textbook_refactor.md#1.4.213_B05bf缓存成本与证据收束)。

B05bg完成[身份与事件模块](../../research/source_reading/lockdep/navigation/P02_Linux_6.12_Lockdep身份与事件接入模块导读.md)，修正功能失败回退对象并补状态地址与完整周期。705项374 validated、313 pending、18 supporting_pending，剩余331项；继续规则引擎模块，未执行目标内核实验。见[B05bg记录](../../governance/migration/repository_textbook_refactor.md#1.4.214_B05bg身份事件模块周期)。

B05bh完成[图与规则模块](../../research/source_reading/lockdep/navigation/P03_Linux_6.12_Lockdep依赖图与规则引擎模块导读.md)，修正缓存登记时序，补锁内重查和IRQ子图闭包。705项375 validated、312 pending、18 supporting_pending，剩余330项；继续查询诊断模块。见[B05bh记录](../../governance/migration/repository_textbook_refactor.md#1.4.215_B05bh图验证与缓存先后)。

B05bi完成[查询与诊断模块](../../research/source_reading/lockdep/navigation/P04_Linux_6.12_Lockdep查询适配与诊断模块导读.md)，补三态、合并边界与pin周期，区分全局有效性和当前查询资格。705项376 validated、311 pending、18 supporting_pending，剩余329项；继续总源码索引与实现审查。见[B05bi记录](../../governance/migration/repository_textbook_refactor.md#1.4.216_B05bi查询资格与连续性诊断)。

B05bj完成[源码总索引](../../research/source_reading/lockdep/navigation/P01_Linux_6.12_Lockdep源码导读.md)审查，收束缓存、提交、失败回退与配置证据边界。705项377 validated、310 pending、18 supporting_pending，剩余328项；继续具体实现，导航完成不代表实现与实验已完成。见[B05bj记录](../../governance/migration/repository_textbook_refactor.md#1.4.217_B05bj源码总索引收束)。

B05bk先修复[锁类登记函数](../../research/source_reading/lockdep/source_explanations/kernel/locking/lockdep.c.md#1.4_register_lock_class锁类注册)缺失解锁、缓存和返回的控制流，完整函数匹配固定源码。该文件仍pending，剩余328项不变；继续上游路径与其他符号审查。见[B05bk记录](../../governance/migration/repository_textbook_refactor.md#1.4.218_B05bk锁类登记控制流修复)。

B05bl恢复身份实现中初始化函数遗漏的统计和停检分支，完整语句匹配固定源码，并说明部分写入与提前返回。文件仍pending，全仓剩余328项不变；继续类型与上游路径整理。见[B05bl记录](../../governance/migration/repository_textbook_refactor.md#1.4.219_B05bl初始化停检分支修复)。

B05bm补齐子键地址身份、两槽缓存与实例/类关系，修正缓存“最近使用”的描述；类型证据与取得端核对。文件仍pending，全仓剩余328项不变，继续上游路径拆分。见[B05bm记录](../../governance/migration/repository_textbook_refactor.md#1.4.220_B05bm子键地址与类缓存布局)。

B05bn按上游路径拆分[身份类型](../../research/source_reading/lockdep/source_explanations/include/linux/lockdep_types.h.md)与[登记实现](../../research/source_reading/lockdep/source_explanations/kernel/locking/lockdep.c.md)，同步真实调用方和评审节点。两份仍pending；拆分后706项377 validated，剩余329项，计数增加来自新增类型文件。见[B05bn记录](../../governance/migration/repository_textbook_refactor.md#1.4.221_B05bn身份类型与登记路径拆分)。

B05bo完成子键与实例映射类型页审查，三类型匹配固定源码，补周期、符号职责和练习。706项378 validated、310 pending、18 supporting_pending，剩余328项；继续登记实现，未执行配置矩阵。见[B05bo记录](../../governance/migration/repository_textbook_refactor.md#1.4.222_B05bo子键映射类型验收)。

B05bp补齐登记实现的六个图锁/入口辅助函数，解释递归状态、停检复查和解锁所有权。整页仍pending，剩余328项不变；继续key查找与生命期。见[B05bp记录](../../governance/migration/repository_textbook_refactor.md#1.4.223_B05bp登记图锁与入口自保护)。

B05bq补齐静态对象识别、类查找与key兜底三个完整函数，说明per-CPU规范地址及错误出口；动态key清理仍待继续，剩余328项不变。见[B05bq记录](../../governance/migration/repository_textbook_refactor.md#1.4.224_B05bq查类与静态身份补全)。

B05br补动态key登记、查询与注销三函数，区分停检退化、RCU等待和业务排空。整页仍pending，全仓剩余328项；继续回收边界和符号账本。见[B05br记录](../../governance/migration/repository_textbook_refactor.md#1.4.225_B05br动态key撤销与等待边界)。

B05bs补回收双缓冲批次、五个回调辅助函数和F0至F4周期；边摘除前提仍待审查，剩余328项。见[B05bs记录](../../governance/migration/repository_textbook_refactor.md#1.4.226_B05bs回收批次与槽位归还)。

B05bt补依赖摘除与链缓存撤销四函数，明确不同存储池的归还时点。整页尚未收束，剩余328项不变。见[B05bt记录](../../governance/migration/repository_textbook_refactor.md#1.4.227_B05bt依赖摘除与链失效)。

B05bu补初始化的两个完成点、链桶配置分支和修改反例，并增加身份模块精确入口。整页仍pending，剩余328项；未执行内核启动与配置矩阵。见[B05bu记录](../../governance/migration/repository_textbook_refactor.md#1.4.228_B05bu启动初始化的两个完成点)。
