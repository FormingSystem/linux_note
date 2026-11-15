---
id: governance.conventions.git_guide
title: "Git协作、提交与发布规范"
kind: reference
status: maintained
domains:
  - governance
---

# 第1章\_Git\_协作\_提交与发布规范

## 1.1\_目标

Git 历史必须直接表达“哪个项目的哪个模块产生了什么可验证结果”。知识正文与仓库维护工具使用同一语法，通过实际修改范围区分；不得再使用 `add`、`update`、`rewrite`、`structure`、`meta` 等无法稳定表达软件变更性质的旧类型。

一次提交必须能够独立审查和回退。实现所必需的测试、Schema、帮助与文档应随实现一起提交；独立治理政策、纯内容重写或发布动作单独提交。

## 1.2\_分支与工作区

`master` 是可发布主线，只接受验证通过的快进提交。先确认当前目录属于目标仓库，再检查分支和未提交内容；不要在同名旧副本中修改，也不要把其他任务的差量直接暂存进来。

```bash
# 当前目录：用户指定的 linux-note 仓库根目录。
git rev-parse --show-toplevel
git status --short --branch
```

第一条确认根目录，第二条显示当前分支与工作区差量。路径不符先处理路径问题；已有修改要先辨认归属。后续示例假定 `origin` 是已核对的远端、远端主线为 `master`，示例分支和相邻目录尚不存在。

任务使用有意义的短生命周期分支。Codex 创建的分支默认采用 `codex/` 前缀，例如 `codex/repository-validation`；分支名不是提交类型，不要求两者相同。并行任务若需要隔离索引与文件，可以使用独立 worktree：

```bash
# 当前目录：linux-note 仓库根目录；先取得远端引用。
git fetch origin
```

`fetch` 更新远端跟踪引用，不把工作区切到远端。确认起点后再创建工作树：

```bash
# 当前目录：linux-note 仓库根目录；目标相邻目录尚不存在。
git worktree add ../work-repository-validation \
  -b codex/repository-validation origin/master
```

新目录具有自己的工作区和索引，起点显式为 `origin/master`；它不会复制当前目录未提交的修改。需要延续已有提交时应明确使用相应起点，而不是误以为任何新工作树都会继承当前文件。

任务准备合入时，先在任务工作树取得最新主线。**只有未推送、未交付、由自己独占的提交** 才可整理历史：

```bash
# 当前目录：任务工作树；任务分支干净且尚未共享。
git fetch origin
```

检查取得的主线差异后，把私人任务提交重放到该起点：

```bash
# 当前目录：同一任务工作树；上一项条件仍成立。
git rebase origin/master
```

若冲突无法可靠解决，先保留诊断，再用 `git rebase --abort` 回到重放前的状态。已经推送或交付的分支不能照搬这一步；应保留已共享提交，按合入方案把主线合并进任务分支并重新验证，或采用开发者明确授权的迁移方案。

完成适用检查后，在承载主线的工作树中切换并快进；工作树有未提交差量时先处理归属，不带着它们切换：

```bash
# 当前目录：用于主线合入的 linux-note 工作树，索引与工作区干净。
git switch master
```

核对主线身份后执行：

```bash
# 当前目录：同一主线工作树，当前分支为 master。
git merge --ff-only codex/repository-validation
```

`--ff-only` 失败说明当前主线不是任务分支的祖先，应回到分支关系检查，不能改用强制移动来掩盖分叉。此动作只更新本地分支，推送或发布仍按本次授权执行。

## 1.3\_提交标题

统一格式：

```text
<类型>[(<project>/<module>)]!?: <中文结果>

- 描述1
- 描述2
```

`(<project>/<module>)` 整体可选，不设项目、模块或语言白名单。需要定位归属时，按照本次修改的真实对象自由填写；变更横跨整个仓库且不存在准确范围时可以省略。范围允许只写项目，也允许写“项目/模块”两层，中文和英文都合法，只禁止会破坏提交语法的空白、括号、冒号和额外斜杠。当前仓库维护者习惯使用与目录一致的英文标识，但这只是个人习惯，不是其他使用者必须遵守的校验规则。`!` 表示破坏性变更。

允许的类型：

| 类型 | 用途 |
| --- | --- |
| `feat` | 新增用户或开发者可观察的能力 |
| `fix` | 修复错误行为 |
| `refactor` | 调整实现或架构，不以新增功能为主 |
| `perf` | 改善性能或资源占用 |
| `security` | 修改权限、校验、供应链或安全边界 |
| `content` | 新增或重写知识正文与研究内容 |
| `docs` | 修改使用说明、设计文档和治理规范 |
| `test` | 新增或调整测试与验证工具 |
| `build` | 修改依赖、构建、安装和打包 |
| `ci` | 修改自动检查与发布流水线 |
| `release` | 发布版本和同步版本清单 |
| `revert` | 撤销已经确认的历史提交 |
| `chore` | 不改变产品、知识或构建语义的维护 |

范围示例仅用于展示命名方式，不构成固定列表：

```text
knowledge/rcu
knowledge/kernel
repository/git
repository/format
repository/obsidian
publication
```

标题示例：

```text
feat(publication/export): 支持按清单导出专题文档
refactor(repository/format)!: 统一文档检查入口
fix(reference/download): 修正外部资料摘要校验
security(reference/download): 限制资料下载的来源与目标范围
content(knowledge/rcu): 补充宽限期状态汇聚过程
docs(repository/git): 更新分支与提交规范
docs: 更新仓库级使用说明
```

禁止使用“更新信息”“修复一些问题”“同步修改”等无法定位结果的描述。

## 1.4\_提交正文

每次提交都必须包含明细：标题后空一行，至少填写一条以 `- ` 开头的非空描述。标题概括结果，明细说明改了哪些内容、关键行为怎样变化或依据什么完成验证；不能只重复标题，也不能保留占位词或补写未实际执行的测试结论。每条明细单独一行，不混入分段标题或散文。

完整提交示例：

```text
refactor(repository/format): 统一文档检查入口

- 集中标题、元数据与链接检查
- 保持检查模式只读
- 验证中文路径与标题锚点
```

明细是给审查者看的 **修改总结**：说明原来有什么问题、关键修改是什么，以及改后行为、阅读理解或适用边界有什么变化。按实际改动选择必要信息，不为凑条数机械拆句。

不得用文件路径清单、文件数量或增删行数代替总结；只有定位关键实现确有必要时才附带路径。不得使用“描述1”之类占位内容、重复标题或编造验证结果。当前钩子对中文结果采用非 ASCII 字符粗筛，并不真正识别语言或核实内容；语法通过后仍要人工确认中文说明准确，并对照实际差异审查。

例如，修改引用计数说明时，应写“区分借用指针与独立引用，明确查找成功后由调用方承担最终 put”，而不是“修改 kref 章节及大纲，共三个文件”。

## 1.5\_提交粒度

一个提交只形成一个结果：

- 功能实现连同必要 Schema、测试与使用说明。
- 一个可独立说明的知识模块新增或重写。
- 一个完整且可验证的架构重构。
- 一项安全边界调整。
- 一次版本发布。

不得按文件类型机械拆分“代码提交”“文档提交”“信息更新提交”。也不得把多个无关模块塞进一个笼统提交。

长任务中的修正仍使用符合本页格式的提交。当前 `commit-msg` 钩子不接受 Git 自动生成的 `fixup!` 标题，所以不能把 `git commit --fixup` 当作已支持的默认流程。确有整理必要且全部提交尚未推送、尚未交付时，可在私人分支上用交互式 rebase 的 squash/fixup 动作合并提交，并为最终结果编写合规信息；不要为省事关闭钩子或重写已经交付的历史。

## 1.6\_提交前验证

在仓库根目录启用本仓库的版本化配置；这些命令写当前仓库配置，不使用 `--global`：

```bash
# 当前目录：linux-note 仓库根目录。
git config core.hooksPath .githooks
git config commit.template governance/templates/git_commit_message.txt
```

首次使用或运行环境改变后执行 `doctor`。Windows 的统一入口需在 MSYS2 Bash 中运行；安装依赖使用 `./format.sh install`，不能把 Git Bash 或 PowerShell 当作支持的安装环境。

下面是知识库通用检查。`check all` 检查路径、标题、元数据和链接，不能替代正文冷读、源码核对、示例运行或完整 Mermaid 渲染：

```bash
# 当前目录：linux-note 仓库根目录；Linux Bash 或 MSYS2 Bash。
./format.sh doctor
./format.sh check all --summary
git diff --check
git status --short
git diff --stat
git diff
```

提交前必须检查暂存区，而不是只看工作区：

```bash
# 当前目录：linux-note 仓库根目录；把路径替换为本次明确修改的文件。
git add -- path/to/changed_file.md
git diff --cached --check
git diff --cached
```

带 shebang 且设计为直接执行的 Shell 脚本必须以 Git 模式 `100755` 提交；只供 `source` 的脚本库使用 `100644`。

## 1.7\_撤销与历史修改

- 工作区修改错误：直接编辑修正。
- 未推送且未交付的最后一次私人提交：可以 `git commit --amend`，仍需重新验证最终差异。
- 未推送且未交付分支中的临时提交：按上文约束用交互式 rebase 整理，不生成钩子拒绝的临时标题。
- 已推送或已交付提交：保留历史，用 `git revert --no-commit <提交>` 准备反向差量，检查后提交为 `revert(<范围>): <中文结果>` 并附明细；Git 自动生成的英文 Revert 标题不符合本仓库格式。合并提交的撤销还须先确认主线父提交，不能盲目指定。
- 主分支禁止 `git reset`、强制移动分支和普通强推。
- 只有经过开发者明确授权的仓库级历史迁移才能使用 `--force-with-lease`，执行前必须创建并验证完整 bundle 备份。

### 1.7.1\_重排前提交怎样从归档读取

仓库按内容职责重新整理提交后，旧稿说明和迁移记录中的提交编号仍用于标识 **重排前的原件**，不能替换成内容不同的新提交编号。旧分支名、清单的基线字段 `baseline_commit` 与当时路径也保留其历史含义；新克隆的主线不保证包含这些旧对象。正文中的外部 Linux、U-Boot 等上游提交属于另外的仓库，不受本仓库历史整理影响。

需要读取旧稿时，先向维护者取得对应的 **完整 Git bundle 归档**。bundle 是保存 Git 对象和引用的文件；这里需要能独立恢复旧历史的完整归档，不能使用依赖另一仓库对象的增量 bundle。先在独立目录恢复历史副本，再按旧提交和当时路径查询，不把归档覆盖到当前工作区。

```bash
# 位置：当前 linux-note 仓库根目录；环境为 Linux Bash 或 MSYS2 Bash。
# 输入已经取得的完整 bundle 文件路径，支持路径中的空格。
read -r -p '完整 bundle 文件路径：' archive_bundle
archive_repo="$PWD/.cache/history_archive.git"
(
    set -e
    test -f "$archive_bundle" || { printf '归档文件不存在。\n' >&2; exit 1; }
    test ! -e "$archive_repo" || { printf '历史副本目录已存在，请先检查。\n' >&2; exit 1; }
    git bundle verify "$archive_bundle"
    mkdir -p .cache
    git clone --mirror "$archive_bundle" "$archive_repo"
    git --git-dir="$archive_repo" fsck --full
)
```

`verify` 检查归档是否可读取及其前提；`clone --mirror` 在新目录建立包含归档引用的裸仓库，不检出文件，也不改当前分支。完整归档应能独立克隆，`fsck --full` 继续检查对象连接与完整性。任何一步失败都先停止并检查归档来源，不从失败的副本继续推断原稿。目录已存在时，本段会拒绝覆盖。

上一段成功后，保留同一终端的 `archive_repo` 变量。例如读取历史 U-Boot 长稿：

```bash
# 位置：同一终端；archive_repo 指向刚通过检查的独立历史副本。
old_commit='d53d5a936389ed6dda3976168ef8321529121fb2'
old_path='knowledge/system_software/uboot/uboot-makefile.md'
git --git-dir="$archive_repo" show "${old_commit}:${old_path}"
```

`show` 只把该提交中该路径的内容输出到终端，不修改当前正文。查询其他原稿时，同时替换旧编号和当时路径；当前文件已移动时不能直接套用今天的路径。若找不到旧对象或路径，应核对归档覆盖范围与原记录，不能用现行正文冒充原稿。归档仅用于追溯，**不要把归档中的旧引用推回当前远端，也不要对当前远端执行 `git push --mirror`**。

## 1.8\_仓库版本

知识库快照使用日期标签，例如 `linux-note-v2026.07`。发布前应完成对应内容、编排产物和链接验证。

## 1.9\_不提交的内容

- 临时测试输出、编辑器缓存和构建产物。
- `.local`、`node_modules`、`dist` 和日志。
- 长期技术正文中的本机绝对路径、个人凭据和访问令牌。`AGENTS.md` 经明确约定的工作树发现入口属于环境说明，不是源码身份；不可据此把机器路径写进技术证据。
- 未确认来源或授权的大体积资料。
- 没有入口说明、环境说明和验证结论的零散实验。
- 可由构建过程重新生成的中间文件。
