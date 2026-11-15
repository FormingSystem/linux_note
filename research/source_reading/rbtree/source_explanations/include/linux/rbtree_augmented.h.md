---
id: research.source_reading.rbtree.parent_implementation
title: "rbtree_augmented.h 父槽删除与增强回调实现"
kind: source
status: evolving
domains: [linux, source_reading]
---

# 第1章\_rbtree\_augmented.h父槽删除与增强回调实现

一个节点记录“谁是我的父”，父节点又记录“谁是我的孩子”，这两种存储地址不会互相自动更新。先看[插入模块的地址关系](../../../navigation/P03_红叶接入与冲突修复导读.md#3.1_空槽与修复游标各归谁所有)，核对两种小操作的赋值方向；再沿[删除周期](../../../navigation/P04_对象摘除与缺黑修复导读.md#4.2_从对象到缺黑父槽)追踪后继移位和缺黑父槽。

| 关联任务 | 入口 |
| --- | --- |
| 固定版本 | [总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界) |
| 上游位置 | [include/linux/rbtree_augmented.h](../../../../linux/include/linux/rbtree_augmented.h) |
| 插入的调用位置 | [公共收尾](../../lib/rbtree.c.md#1.2_父槽与颜色收尾) |
| 另一个使用场景 | [P11 结构删除](../../../../../../knowledge/kernel/data_structures/红黑树_rb-tree/P11_Linux_6.12_内核_rbtree_删除与缺黑修复.md#11.2_rbtree_删除前半段_rb_erase%28%29_与结构删除) |

结构正确以后，带子树统计的业务还有第二项责任：让摘要随同一轮接入、摘除和旋转变化。后半部分因此继续核对三个回调、生成模板和缓存包装，说明它们怎样接到前半部分的改边过程；不能仅按文件名把这里都理解为独立的“增强树算法”。

中文 Doxygen 与中文行内注释为仓库补充、非上游原文。函数体保持固定语句；这里是内部辅助层，不是供调用者跳过插入/删除接口直接修坏树的公共契约。

## 1.1\_父色打包写入

一般取父会去掉低两位，颜色取最低一位。该版本红为 0、黑为 1；Linux 的节点对齐为打包提供低位空间。RB_RED 与 RB_BLACK 是分别表示红 0、黑 1 的颜色宏。这里一次写入的是新父地址加给定颜色，旧父/色都会被覆盖。

```c
/**
 * rb_set_parent_color - 仓库阅读说明：同时替换节点的父地址与颜色。
 * @rb: 要改写的有效节点。
 * @p: 新父节点，整树根时为 NULL。
 * @color: 该版本的红 0 或黑 1。
 *
 * 不修改 p 的孩子槽，不检查地址对齐或参数是否合法。
 */
static inline void rb_set_parent_color(struct rb_node *rb,
				       struct rb_node *p, int color)
{
	rb->__rb_parent_color = (unsigned long)p + color;
}
```

实现原理：I1 挂接用红色零位初始化；I3 在父子关系不变时重写颜色；I5 则同时改变下沉节点的父与颜色。它只修改 rb 自身的打包字段，没有替调用者更新任何外部入口。不要把打包整型加法解释为 C 指针的“加一个节点”。

可修改性：传错颜色、未对齐地址或改变打包格式都会影响所有取父与测色路径。若要保留旧颜色，应使用相应的另一接口，不能直接调用本函数却期待它自动保留；相反，只想变色却给错父地址也会破坏遍历。

## 1.2\_替换父节点或根的入口槽

调用者已经知道 old 占哪个外部位置，现在只把那个位置改指向 new。new 可以是有效节点，也可以是 NULL，表示把这个槽清空。这正是插入旋转和删除回接都需要的公共动作。下面 WRITE_ONCE 宏约束指定槽的单次写入，不提供整轮操作的互斥或原子性。

```c
/**
 * __rb_change_child - 仓库阅读说明：替换父节点或根保存的一条入口边。
 * @old: 原来占据父孩子槽或根槽的节点。
 * @new: 新的槽值，允许 NULL。
 * @parent: old 的真实父节点；NULL 表示 old 为整树根。
 * @root: 整棵树的根对象，仅根替换路径使用。
 *
 * old 必须是 parent 的左孩子或右孩子之一。
 * 只改 parent->left/right 或 root->rb_node，不改 old/new 的
 * parent、color、left、right；新节点的父色由调用者另行设置。
 */
static inline void
__rb_change_child(struct rb_node *old, struct rb_node *new,
		  struct rb_node *parent, struct rb_root *root)
{
	/* 仓库补充：parent 非空时，old 必须是它的一个真实孩子。 */
	if (parent) {
		if (parent->rb_left == old)
			WRITE_ONCE(parent->rb_left, new);
		else
			WRITE_ONCE(parent->rb_right, new);
	} else
		/* 仓库补充：old 原为整树根，因此改根槽而非父孩子槽。 */
		WRITE_ONCE(root->rb_node, new);
}
```

实现原理：父非空时先比较左孩子；左边不是 old，就按调用前提写右边。代码没有再次检查右孩子是否真的是 old。所以这个 else 是对已成立前提的使用，不是“无论 old 来自哪里都能正确找到槽”的搜索。父为空才进入根替换。WRITE_ONCE 作用于这一条共享入口边，不把整次旋转变成原子动作。

可修改性：把 unrelated 节点当 old 传入会覆盖错误的右孩子；只调用此函数而不维护 new 的父色，向下与向上关系可能矛盾。若参数 parent=NULL 但 old 并非根，则会直接覆盖根槽。插入 I5 由[收尾函数](../../lib/rbtree.c.md#1.2_父槽与颜色收尾)先完成身份交接再调用它；完整时序见[模块 I5](../../../navigation/P03_红叶接入与冲突修复导读.md#3.2_一轮插入怎样推进)，对应最后一条外部槽写入箭头。

两函数都不取得锁、不分配/释放对象，也不执行动态树验证。调用者必须先持有该树要求的写侧保护。返回[插入导读](../../../navigation/P03_红叶接入与冲突修复导读.md#3.2_一轮插入怎样推进)或[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.2_按问题选择源码入口)。

## 1.3\_结构摘除与缺黑父槽

取消的是业务对象 node，移动的是同一棵树中的 successor；copy 只复制增强值，不复制业务对象。先在[删除模块 D1/D2](../../../navigation/P04_对象摘除与缺黑修复导读.md#4.2_从对象到缺黑父槽)定位两种地址，再读以下固定函数。上游位置仍为本页表格的 include/linux/rbtree_augmented.h。

注释用 BST 指二叉搜索树（Binary Search Tree），用 NIL 表示概念上的空叶子；Linux 实际以 NULL 孩子指针表示空叶，不分配独立 NIL 对象。

以下中文 Doxygen 与行内说明为仓库补充、非上游原文。保留原教材逐步图解，函数语句与固定对象一致。注释中的“原位置”必须区分两种后继：深后继留下 parent.left；直接右孩子移到 node 位置后，留下的是 successor.right，所以 parent 设为 successor。删除唯一黑根得到空树时，parent=NULL，返回 NULL，不进入颜色修复。

```c
/**
 * __rb_erase_augmented - 删除增强型红黑树中的一个节点
 * @node:    要删除的红黑树节点。
 *           该节点必须已经链接在 @root 表示的红黑树中。
 *
 * @root:    红黑树根。
 *           如果删除的是根节点，或者替换后根节点发生变化，
 *           会通过 @root 更新 root->rb_node。
 *
 * @augment: 增强型红黑树回调。
 *           普通红黑树不需要维护额外字段，会传入 dummy callbacks。
 *
 *           copy(old, new):
 *             当 new 替代 old 的树中位置时，
 *             把 old 的增强信息复制给 new。
 *
 *           propagate(node, stop):
 *             从 node 开始向上更新增强信息；
 *             stop 不包含在更新范围内；NULL 表示没有更低的停止界。
 *             回调也可在增强值不变时提前停止，不保证每次都走到根。
 *
 *           rotate(old, new):
 *             删除后的颜色修复阶段如果发生旋转，用于同步增强信息。
 *
 * 返回：
 *   NULL:
 *     删除结构调整阶段已经完成局部颜色处理，
 *     不需要再进入 __rb_erase_color()。
 *
 *   非 NULL:
 *     返回删除修复的起始父节点。
 *     表示某条路径少了一个黑色贡献，需要后续做红黑树删除修复。
 */
static __always_inline struct rb_node *
__rb_erase_augmented(struct rb_node *node,
		     struct rb_root *root,
		     const struct rb_augment_callbacks *augment)
{
	/*
	 * child = node 的右孩子。
	 * tmp   = node 的左孩子。
	 *
	 * 注意：
	 *   这里 tmp 只是临时变量。
	 *   后面它会被复用为其他含义，阅读时必须看最近一次赋值。
	 *
	 * 删除分两层看：
	 *
	 *   第一层：BST 结构删除
	 *     - 0 个孩子 / 1 个孩子：直接用孩子替换 node；
	 *     - 2 个孩子：找中序后继 successor 替换 node。
	 *
	 *   第二层：红黑树颜色处理
	 *     - 如果实际被摘掉的位置损失了黑色贡献，
	 *       并且没有红孩子可以染黑补位，
	 *       就返回 rebalance 起点给 __rb_erase_color()。
	 */
	struct rb_node *child = node->rb_right;
	struct rb_node *tmp = node->rb_left;
	struct rb_node *parent, *rebalance;
	unsigned long pc;

	if (!tmp) {
		/*
		 * Case 1-A：node 没有左孩子。
		 *
		 * 这里 tmp 仍然表示 node->rb_left。
		 *
		 * 结构可能是：
		 *
		 *        node
		 *          \
		 *          child
		 *
		 * 也可能是：
		 *
		 *        node
		 *
		 * BST 删除上，直接用 child 替换 node。
		 *
		 * 红黑树颜色上：
		 *
		 *   1. 如果 child 存在：
		 *
		 *          node(B)
		 *             \
		 *            child(R)
		 *
		 *      这是合法红黑树反推出来的。
		 *      因为 node 只有一个真实孩子，另一侧是 NIL(B)，
		 *      所以唯一真实孩子只能是红色，node 只能是黑色。
		 *
		 *      删除 node 后，让 child 继承 node 的 parent + color。
		 *      等价于 child(R) -> child(B)，黑高局部恢复。
		 *
		 *   2. 如果 child 不存在：
		 *
		 *      删除的是叶子 node。
		 *      删除红叶子不破坏黑高；
		 *      删除黑叶子会造成缺黑，需要从 parent 开始修复。
		 */
		pc = node->__rb_parent_color;
		parent = __rb_parent(pc);

		/*
		 * 用 child 替换 node 在父节点中的位置。
		 *
		 * 只修改 parent/root 指向孩子的边：
		 *
		 *        parent -> node
		 *
		 * 改成：
		 *
		 *        parent -> child
		 *
		 * child 的 parent/color 由后续代码负责设置。
		 */
		__rb_change_child(node, child, parent, root);

		if (child) {
			/*
			 * child 顶替 node。
			 *
			 * child 继承 node 的 parent + color。
			 * 在这个分支中，node 必然是黑色，
			 * 所以 child 从红色变成黑色，局部黑高已经补回。
			 */
			child->__rb_parent_color = pc;
			rebalance = NULL;
		} else
			/*
			 * 删除叶子 node。
			 *
			 * 如果 node 是黑色，删除后这条路径少一个黑节点，
			 * 需要从 parent 开始删除修复。
			 *
			 * 如果 node 是红色，删除后不影响黑高。
			 */
			rebalance = __rb_is_black(pc) ? parent : NULL;

		/*
		 * node 被 child/NULL 替换后，
		 * parent 的子树结构发生变化。
		 *
		 * 增强字段从 parent 开始向上更新。
		 */
		tmp = parent;
	} else if (!child) {
		/*
		 * Case 1-B：node 有左孩子，但没有右孩子。
		 *
		 * 结构：
		 *
		 *        node
		 *        /
		 *      tmp
		 *
		 * BST 删除上，直接用 node->left 替换 node。
		 *
		 * 红黑树颜色上，合法结构只能是：
		 *
		 *        node(B)
		 *        /
		 *      tmp(R)
		 *
		 * 删除 node 后，让 tmp 继承 node 的 parent + color。
		 * 等价于 tmp(R) -> tmp(B)，局部黑高恢复。
		 */
		tmp->__rb_parent_color = pc = node->__rb_parent_color;
		parent = __rb_parent(pc);

		/*
		 * 用 node->left 替换 node。
		 */
		__rb_change_child(node, tmp, parent, root);

		/*
		 * tmp 已经继承 node 的黑色，
		 * 不需要进入删除颜色修复。
		 */
		rebalance = NULL;

		/*
		 * parent 的子树结构发生变化，
		 * 增强字段从 parent 开始更新。
		 */
		tmp = parent;
	} else {
		/*
		 * Case 2 / Case 3：node 同时有左孩子和右孩子。
		 *
		 * 这是 BST 删除里的“双孩子删除”。
		 *
		 * 不能仅改入口而丢下另一个孩子；直接提某个孩子还须另行回接，
		 * 否则可能破坏 BST 的中序顺序。
		 *
		 * 正确做法：
		 *
		 *   1. 找 node 的中序后继 successor；
		 *      successor 是 node 右子树中的最小节点。
		 *
		 *   2. 用 successor 接管 node 的树中位置；
		 *      这样能保证：
		 *
		 *          node 左子树全部 <= successor（唯一键时严格小于）
		 *          successor <= node 右子树剩余节点
		 *
		 *      中序遍历顺序不乱。
		 *
		 *   3. successor 从原位置被拿走后，
		 *      它原来的位置相当于发生一次“至多一个孩子”的删除。
		 *
		 *   4. 后续再根据 successor 原位置损失的颜色贡献，
		 *      判断是否需要进入红黑树删除修复。
		 *
		 * 注意：
		 *   这里的 child = node->rb_right。
		 *   successor 初始设为 child，也就是先假设右孩子就是后继。
		 */
		struct rb_node *successor = child, *child2;

		/*
		 * 这里 tmp 被重新赋值。
		 *
		 * 之前 tmp 表示 node->rb_left；
		 * 现在 tmp 表示：
		 *
		 *     child->rb_left
		 *     也就是 node->rb_right->rb_left
		 *
		 * 它用来判断：
		 *
		 *   Case 2:
		 *     node 的右孩子没有左孩子，
		 *     所以后继就是 node->rb_right 本身。
		 *
		 *   Case 3:
		 *     node 的右孩子还有左子树，
		 *     所以后继在右子树更深处，需要沿左链查找。
		 */
		tmp = child->rb_left;
		if (!tmp) {
			/*
			 * Case 2：node 的中序后继就是 node 的右孩子。
			 *
			 * 条件：
			 *
			 *     successor = node->rb_right
			 *     successor->rb_left == NULL
			 *
			 * 删除前：
			 *
			 *        node
			 *        /  \
			 *       x    successor
			 *              \
			 *              child2
			 *
			 * 删除后：
			 *
			 *        successor
			 *        /       \
			 *       x        child2
			 *
			 * 这个 case 的关键点：
			 *
			 *   1. successor 本来就是 node->rb_right。
			 *
			 *   2. 因此不需要设置：
			 *
			 *          successor->rb_right = child;
			 *
			 *      因为 child 本身就是 successor。
			 *      如果这么写，会变成 successor->rb_right = successor，
			 *      形成自环。
			 *
			 *   3. 这里只需要记录：
			 *
			 *          parent = successor;
			 *          child2 = successor->rb_right;
			 *
			 *      parent 表示 successor 原位置的父修复点。
			 *      在 Case 2 中，successor 原位置和新位置贴在一起，
			 *      所以 parent 就是 successor 自己。
			 *
			 *   4. 后面的公共代码会继续完成：
			 *
			 *          successor->rb_left = node->rb_left;
			 *          用 successor 替换 node；
			 *          successor 继承 node 的 parent + color。
			 */
			parent = successor;
			child2 = successor->rb_right;

			/*
			 * successor 将接管 node 的树中位置。
			 *
			 * 对增强型红黑树来说，successor 在逻辑上替代 node，
			 * 所以需要复制 node 的增强信息。
			 */
			augment->copy(node, successor);
		} else {
			/*
			 * Case 3：node 的中序后继在右子树更深处。
			 *
			 * 条件：
			 *
			 *     node->rb_right->rb_left != NULL
			 *
			 * 也就是说，node 的右孩子不是右子树最小节点。
			 * 必须继续沿左链查找最左节点。
			 *
			 * 删除前：
			 *
			 *        node
			 *        /  \
			 *       x    child
			 *            /
			 *          ...
			 *          /
			 *       parent
			 *        /
			 *   successor
			 *        \
			 *        child2
			 *
			 * 删除后：
			 *
			 *        successor
			 *        /       \
			 *       x        child
			 *                /
			 *              ...
			 *              /
			 *           parent
			 *            /
			 *         child2
			 *
			 * 这个 case 和 Case 2 的区别：
			 *
			 *   1. successor 不是 node->rb_right。
			 *
			 *   2. 必须先把 successor 从原位置摘掉：
			 *
			 *          parent->rb_left = child2;
			 *
			 *   3. successor 替换 node 后，必须接管 node 的右子树：
			 *
			 *          successor->rb_right = child;
			 *
			 *      否则 node 的右子树会丢失。
			 */
			do {
				/*
				 * 沿 node 右子树一路向左，
				 * 找到右子树中的最小节点 successor。
				 *
				 * 循环结束后：
				 *
				 *   successor = node 右子树中的最左节点；
				 *   parent    = successor 原位置上的父节点；
				 *   successor->rb_left == NULL。
				 */
				parent = successor;
				successor = tmp;
				tmp = tmp->rb_left;
			} while (tmp);

			/*
			 * successor 是最左节点，所以没有左孩子。
			 * 但它可能有右孩子 child2。
			 *
			 * successor 从原位置被拿走后，
			 * child2 会顶替 successor 原来的位置。
			 */
			child2 = successor->rb_right;

			/*
			 * 把 successor 从原位置摘掉。
			 *
			 * 原来：
			 *
			 *        parent
			 *        /
			 *   successor
			 *        \
			 *       child2
			 *
			 * 改成：
			 *
			 *        parent
			 *        /
			 *      child2
			 */
			WRITE_ONCE(parent->rb_left, child2);

			/*
			 * successor 将替代 node。
			 *
			 * 因为 Case 3 中 successor != child，
			 * 所以必须让 successor 接管 node 的右子树 child。
			 */
			WRITE_ONCE(successor->rb_right, child);
			rb_set_parent(child, successor);

			/*
			 * successor 替代 node 的逻辑位置，
			 * 复制 node 的增强信息。
			 */
			augment->copy(node, successor);

			/*
			 * successor 原位置被 child2 替代后，
			 * parent 到 successor 之间这段路径的增强信息需要更新。
			 */
			augment->propagate(parent, successor);
		}

		/*
		 * Case 2 / Case 3 共同部分：
		 *
		 * successor 已经确定要接管 node 的位置。
		 *
		 * node 的左子树整体可以挂到 successor 左边。
		 *
		 * 依据是 BST 顺序：
		 *
		 *   node 左子树所有节点 <= node
		 *   successor 来自 node 右子树，因此 successor >= node（唯一键时严格大于）
		 *
		 * 所以：
		 *
		 *   node 左子树所有节点 <= successor
		 */
		tmp = node->rb_left;
		WRITE_ONCE(successor->rb_left, tmp);
		rb_set_parent(tmp, successor);

		/*
		 * successor 接到 node 原来的父节点下面。
		 *
		 * pc 保存 node 原来的 parent + color。
		 * __rb_change_child() 只负责把父节点指向 node 的边，
		 * 改成指向 successor。
		 */
		pc = node->__rb_parent_color;
		tmp = __rb_parent(pc);
		__rb_change_child(node, successor, tmp, root);

		if (child2) {
			/*
			 * successor 原位置由 child2 顶替。
			 *
			 * 因为 successor 是右子树最左节点，
			 * 所以 successor 没有左孩子。
			 *
			 * 如果 child2 存在，那么从合法红黑树性质可以反推：
			 *
			 *     successor 原来是黑色；
			 *     child2 原来是红色。
			 *
			 * successor 从原位置被拿走后，
			 * 把 child2 染黑即可补回这一侧的黑色贡献。
			 *
			 * 因此不需要进入 __rb_erase_color()。
			 */
			rb_set_parent_color(child2, parent, RB_BLACK);
			rebalance = NULL;
		} else {
			/*
			 * successor 原位置没有 child2 可以顶替。
			 *
			 * 此时要看 successor 被拿走前的原始颜色：
			 *
			 *   如果 successor 原来是红色：
			 *     红节点不贡献黑高，拿走后不需要修复。
			 *
			 *   如果 successor 原来是黑色：
			 *     这条路径少了一个黑色贡献，
			 *     需要从 parent 开始做删除修复。
			 *
			 * 注意：
			 *   这里必须在 successor 继承 node 的颜色之前判断。
			 *
			 *   因为下面才会执行：
			 *
			 *       successor->__rb_parent_color = pc;
			 *
			 *   执行之后，successor 的颜色就变成 node 原来的颜色了，
			 *   不再是 successor 原位置上的原始颜色。
			 */
			rebalance = rb_is_black(successor) ? parent : NULL;
		}

		/*
		 * successor 正式继承 node 原来的 parent + color。
		 *
		 * 这表示：
		 *
		 *   successor 在 node 原来的位置上，
		 *   对外表现为 node 原来的颜色。
		 *
		 * 这样 node 原位置的黑高关系尽量保持不变。
		 *
		 * 真正可能需要修复的是 successor 原来的位置，
		 * 上面已经通过 child2 / rebalance 判断处理。
		 */
		successor->__rb_parent_color = pc;

		/*
		 * successor 是替换后的局部根。
		 * 最终增强字段从 successor 开始继续向上更新。
		 */
		tmp = successor;
	}

	/*
	 * 删除或替换完成后，向上更新增强字段。
	 *
	 * tmp 在不同分支中被设置为不同的更新起点：
	 *
	 *   Case 1:
	 *     tmp = parent
	 *
	 *   Case 2 / Case 3:
	 *     tmp = successor
	 */
	augment->propagate(tmp, NULL);

	/*
	 * 返回删除修复起点。
	 *
	 * NULL:
	 *   删除过程中已经完成局部颜色处理，
	 *   不需要再进入 __rb_erase_color()。
	 *
	 * 非 NULL:
	 *   successor/node 原位置损失了一个黑色贡献，
	 *   需要从 rebalance 开始做红黑树删除修复。
	 */
	return rebalance;
}
```

**实现原理：** D1 先确定可摘位置，再由 D2 读该位置原颜色。两个孩子时，successor 接替 node 的外部身份，而缺黑发生在 successor 离开的方向；必须先测 successor 原颜色，再覆盖为 node 的父色。child2 非空时，它只能是红色，设置黑色便抵偿原位置的黑贡献。返回值只在调用栈中交给删除修复函数，没有写进 rb_node 的某个“缺黑字段”。

copy 只是给 successor 一份旧子树增强值作为起点。深后继分支先改 parent.left，再令 successor.right 指向原右子树，随后 propagate(parent, successor) 更新受影响的旧路径；此时 successor 的父色尚未完成交接，stop 是排他的停止对象，不能越过它。最后 propagate(tmp,NULL) 从移位后的 successor 或单孩子删除的父节点更新上层；具体回调可因值不变早停。拓扑方向可用不等于所有父指针都已闭合，不能把此回调当作任意全树遍历点。

**可修改性：** 不能把 successor 颜色检查移到父色覆盖之后，也不能在直接后继分支执行 successor.right=child，那会让节点指向自身。不能把 copy 替换成业务结构整体赋值；增强字段之外的 key、请求身份与引用关系应保持原对象含义。WRITE_ONCE 的写序与此前路径约束仍须保留。功能代码不检验成员、不取锁、不释放对象，错误前提不会转成可恢复的错误码。

[状态关系图](../../../navigation/P04_对象摘除与缺黑修复导读.md#4.1_谁拥有地址和颜色)中的“写孩子槽/父色”由本函数执行；[完整时序](../../../navigation/P04_对象摘除与缺黑修复导读.md#4.2_从对象到缺黑父槽)中 D1 的摘除、copy/propagate 和 D2 的返回正对应这些语句。回到[教材结构删除](../../../../../../knowledge/kernel/data_structures/红黑树_rb-tree/P11_Linux_6.12_内核_rbtree_删除与缺黑修复.md#11.2_rbtree_删除前半段_rb_erase%28%29_与结构删除)或[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.2_按问题选择源码入口)。

## 1.4\_保持颜色的父地址替换

孩子的父节点改变，但颜色不应因此变化。rb_color 取得最低颜色位，rb_set_parent 在保留这一位的前提下换入新的父地址；不要和 1.1 中同时指定新颜色的函数混淆。上游位置仍为 include/linux/rbtree_augmented.h，中文 Doxygen 为仓库补充、非上游原文。

```c
/**
 * rb_set_parent - 保留颜色，替换打包字段中的父地址。
 * @rb: 存活的有效节点。
 * @p: 新父地址；根节点可为 NULL。
 * 不反向更新 p 的孩子槽。
 */
static inline void rb_set_parent(struct rb_node *rb, struct rb_node *p)
{
	rb->__rb_parent_color = rb_color(rb) + (unsigned long)p;
}
```

**实现原理：** Linux 节点对齐留下低位空间，父地址与最低颜色位相加不会改掉地址部分。本函数在[替换 R2](../../../navigation/P06_同键替换与旧对象退出导读.md#6.2_一轮替换怎样交接入口)配合前向结构复制使用；只改它而不改前向边会使两个方向矛盾。**可修改性：** 不可把保色赋值随意换成强制黑色，也不可绕过成员与寿命前提。宿主 Windows 的 unsigned long 不能装下 64 位指针，教材行为检查明确用 uintptr_t 适配；本页保留 Linux 原文。

## 1.5\_RCU外部入口发布

这里 RCU 指读复制更新（Read-Copy Update）。此助手与 1.2 选择同一条外部槽，但通过 rcu_assign_pointer 发布。需要先理解[RCU 公共接口索引](../../../../rcu/navigation/P01_Linux_6.12_RCU源码总阅读索引.md#1.6_建议的源码阅读顺序)的匹配读写和寿命前提；发布宏本体只在[RCU 唯一实现](../../../../rcu/source_explanations/P01_Linux_6.12_RCU_公共接口与检查机制源码详解.md#1.3.1_rcu_assign_pointer发布实现)展开。本函数仍来自上游 include/linux/rbtree_augmented.h。

```c
/**
 * __rb_change_child_rcu - 最后发布已准备节点到父或根入口。
 * @old: 原槽中的有效节点。
 * @new: 已完成内部初始化的替代节点。
 * @parent: old 的实际父；NULL 表示 old 为根。
 * @root: 根对象；调用者已串行化写者。
 * 不检查 old 是否属于 parent，不等待读者，也不修 new 自身父色。
 */
static inline void
__rb_change_child_rcu(struct rb_node *old, struct rb_node *new,
		      struct rb_node *parent, struct rb_root *root)
{
	if (parent) {
		if (parent->rb_left == old)
			rcu_assign_pointer(parent->rb_left, new);
		else
			rcu_assign_pointer(parent->rb_right, new);
	} else
		rcu_assign_pointer(root->rb_node, new);
}
```

中文 Doxygen 为仓库补充、非上游原文。**实现原理：** parent 非空时，old 若不等于左孩子就按前提写右槽；parent 为空则发布 root.rb_node。RCU 版本的差别在该槽的发布方式，不是自动给整棵树加读写锁。读者必须采用匹配的入口取得和寿命协议；旧节点仍需在 R4 满足回收条件。

**可修改性：** 不能把“父槽已发布”解释为旧读者不再使用 old，也不能擅自重写旧孩子边后立即释放。操作错误树或错误 parent 会发布到错误槽，函数没有失败回滚。复用[地址关系图](../../../navigation/P06_同键替换与旧对象退出导读.md#6.1_地址身份与排序位置)与[完整时序](../../../navigation/P06_同键替换与旧对象退出导读.md#6.2_一轮替换怎样交接入口)：1.4 对应 R2 孩子父地址写入，本节对应 R3 外部入口发布；R4 等待/回收不在本页函数内。返回[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.2_按问题选择源码入口)。


父色编码相对保存的 6.1 原文有实际语句差异，见[固定版本比较](../../../../../../knowledge/kernel/data_structures/红黑树_rb-tree/P29_普通旋转与Linux修复的完成边界.md#29.4_怎样读历史版本而不混用证据)。本页仍按当前固定提交的加法写法，不反向改写历史原文。

## 1.6\_颜色位与父地址掩码

[布局导读 T2](../../../navigation/P07_节点布局与编码状态导读.md#7.2_沿一个节点的成员周期读写字段)需要同时读父与颜色。下面来自固定 include/linux/rbtree_augmented.h，中文 Doxygen 为仓库补充。

```c
/** 固定颜色编码：零为红，一为黑；不是任意业务状态枚举。 */
#define	RB_RED		0
#define	RB_BLACK	1

/** __rb_parent - 仓库阅读说明：从有效的打包整型值还原父地址。 */
#define __rb_parent(pc)    ((struct rb_node *)(pc & ~3))

/** 以下整数形式只看最低颜色位，不验证编码是否合法。 */
#define __rb_color(pc)     ((pc) & 1)
#define __rb_is_black(pc)  __rb_color(pc)
#define __rb_is_red(pc)    (!__rb_color(pc))
/** 以下节点形式会读取字段，因此必须传入存活的非 NULL 节点。 */
#define rb_color(rb)       __rb_color((rb)->__rb_parent_color)
#define rb_is_red(rb)      __rb_is_red((rb)->__rb_parent_color)
#define rb_is_black(rb)    __rb_is_black((rb)->__rb_parent_color)
```

实现原理：父地址掩掉低两位，颜色只用其中最低一位；这不赋予第二低位一个通用业务含义。rb_set_parent 保留的是 rb_color 读出的最低位，rb_set_parent_color 直接使用调用者给定的新颜色，二者都不是任意低位标记保存器。合法对齐父地址与 0/1 相加不会进位到父地址部分；这是当前加法写法与按位或在这些前提下等价的原因，不是可以忽略输入条件的理由。

游离标记是整个字段等于自身地址，最低位为零并不代表它应当参加红红冲突修复。理论上的黑色 NIL 也不意味着 rb_is_black(NULL) 合法；该宏先解引用 rb。具体算法必须先依赖分支前提确认节点有效，再读颜色。源文件中快速直接还原红父的操作还要求红色零位前提，见 [rb_red_parent](../../lib/rbtree.c.md#1.1_rb_red_parent的红色前提)。

可修改性：改颜色编码、对齐或宏类型会联动所有更新路径；手动发明第二低位的用途可能被保色换父丢弃。返回[布局导读](../../../navigation/P07_节点布局与编码状态导读.md#7.3_不要从一组位推出另一种状态)和[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.2_按问题选择源码入口)。

## 1.7\_三个回调的结构契约

只改链接能维持排序，却不会自动改变外围对象里的子树统计。例如摘掉最大值对象以后，祖先保存的最大值仍可能是旧值。公共树代码不知道业务字段在哪，因此在路径变化、位置接替和旋转三类事件上交给业务回调处理，回调再从嵌入节点还原摘要所属对象。

propagate 的 stop 由调用位置给出；通用模板不包含 stop，copy 不复制业务载荷，rotate 不管理对象寿命。回调操作的摘要地址属于具体业务结构体，公共层只传 rb_node 地址。

```c
/**
 * rb_augment_callbacks - 提供路径传播、位置接替和旋转三个结构事件入口。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
struct rb_augment_callbacks {
	void (*propagate)(struct rb_node *node, struct rb_node *stop);
	void (*copy)(struct rb_node *old, struct rb_node *new);
	void (*rotate)(struct rb_node *old, struct rb_node *new);
};
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。


## 1.8\_通用模板的停止与移交

三种回调经常只在“业务对象类型、嵌入成员、摘要字段和重算规则”上不同。RB_DECLARE_CALLBACKS 宏把共同的传播与移交骨架生成出来，避免每个调用者手写一份父链循环；代价是业务重算器必须严格遵守停止契约。

RBSTATIC 控制回调表可见性，RBNAME 命名表及函数；RBSTRUCT 是业务结构体类型参数，RBFIELD 是其中的嵌入节点成员名参数，两者用于还原对象，RBAUGMENTED 是摘要字段，RBCOMPUTE(node,exit) 写计算值并返回是否可停止。propagate 传 true，while 排除 stop；copy 只写摘要；rotate 将 old 的旧整体值交给 new，再以 false 强制重算 old。旋转继承要求摘要对同一对象集合不因树形改变。A2 在子摘要有效的前提下上推，A3 利用整体集合不变移交，A5 的 copy 则只提供删除接替的临时起点。

```c
/**
 * RB_DECLARE_CALLBACKS - 生成回调表；传播遇到未变结果停止，旋转先移交旧摘要再重算。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
#define RB_DECLARE_CALLBACKS(RBSTATIC, RBNAME,				\
			     RBSTRUCT, RBFIELD, RBAUGMENTED, RBCOMPUTE)	\
static inline void							\
RBNAME ## _propagate(struct rb_node *rb, struct rb_node *stop)		\
{									\
	while (rb != stop) {						\
		RBSTRUCT *node = rb_entry(rb, RBSTRUCT, RBFIELD);	\
		if (RBCOMPUTE(node, true))				\
			break;						\
		rb = rb_parent(&node->RBFIELD);				\
	}								\
}									\
static inline void							\
RBNAME ## _copy(struct rb_node *rb_old, struct rb_node *rb_new)		\
{									\
	RBSTRUCT *old = rb_entry(rb_old, RBSTRUCT, RBFIELD);		\
	RBSTRUCT *new = rb_entry(rb_new, RBSTRUCT, RBFIELD);		\
	new->RBAUGMENTED = old->RBAUGMENTED;				\
}									\
static void								\
RBNAME ## _rotate(struct rb_node *rb_old, struct rb_node *rb_new)	\
{									\
	RBSTRUCT *old = rb_entry(rb_old, RBSTRUCT, RBFIELD);		\
	RBSTRUCT *new = rb_entry(rb_new, RBSTRUCT, RBFIELD);		\
	new->RBAUGMENTED = old->RBAUGMENTED;				\
	RBCOMPUTE(old, false);						\
}									\
RBSTATIC const struct rb_augment_callbacks RBNAME = {			\
	.propagate = RBNAME ## _propagate,				\
	.copy = RBNAME ## _copy,					\
	.rotate = RBNAME ## _rotate					\
};
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。


## 1.9\_从本节点标量生成最大值

若摘要恰好是整棵子树的最大标量，就能把重算规则进一步固定为“本节点值、左摘要、右摘要取最大”。RB_DECLARE_CALLBACKS_MAX 是生成这种特定计算器的宏，不是任意增强量都能套用的模板。

RBTYPE 是最大值的类型参数，需要能正确表示业务原始值和子树摘要。这里 RBCOMPUTE(node) 返回本节点原始标量，与通用宏的双参数重算器不是同一契约。生成的 RBNAME_compute_max 负责读取存在的孩子、计算最大值、比较旧缓存和写入；随后把这个计算器交给通用模板。叶子初始化仍归业务方；预写缓存会破坏 A2 对旧结果的比较。

```c
/**
 * RB_DECLARE_CALLBACKS_MAX - 合并自身标量与有效孩子摘要，允许在结果未变时停止。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
#define RB_DECLARE_CALLBACKS_MAX(RBSTATIC, RBNAME, RBSTRUCT, RBFIELD,	      \
				 RBTYPE, RBAUGMENTED, RBCOMPUTE)	      \
static inline bool RBNAME ## _compute_max(RBSTRUCT *node, bool exit)	      \
{									      \
	RBSTRUCT *child;						      \
	RBTYPE max = RBCOMPUTE(node);					      \
	if (node->RBFIELD.rb_left) {					      \
		child = rb_entry(node->RBFIELD.rb_left, RBSTRUCT, RBFIELD);   \
		if (child->RBAUGMENTED > max)				      \
			max = child->RBAUGMENTED;			      \
	}								      \
	if (node->RBFIELD.rb_right) {					      \
		child = rb_entry(node->RBFIELD.rb_right, RBSTRUCT, RBFIELD);  \
		if (child->RBAUGMENTED > max)				      \
			max = child->RBAUGMENTED;			      \
	}								      \
	if (exit && node->RBAUGMENTED == max)				      \
		return true;						      \
	node->RBAUGMENTED = max;					      \
	return false;							      \
}									      \
RB_DECLARE_CALLBACKS(RBSTATIC, RBNAME,					      \
		     RBSTRUCT, RBFIELD, RBAUGMENTED, RBNAME ## _compute_max)
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。


## 1.10\_增强插入只接入旋转回调

节点挂接会改变祖先包含的对象集合，旋转又会改变局部子树边界，这两件事不能只靠一个通知混在一起处理。rb_insert_augmented 接入的是第二件事：本包装只访问 augment->rotate，不调用 propagate。A1、A2 必须由完整业务插入负责；之后无旋转也不意味着祖先摘要自动更新。底层修复仍沿既有 lib/rbtree.c 的插入状态机。

```c
/**
 * rb_insert_augmented - 调用者已挂接并维护路径摘要，本函数把旋转回调交给平衡修复。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
static inline void
rb_insert_augmented(struct rb_node *node, struct rb_root *root,
		    const struct rb_augment_callbacks *augment)
{
	__rb_insert_augmented(node, root, augment->rotate);
}
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。


## 1.11\_缓存增强插入的挂接与传播

同时需要最左对象和子树摘要的调用者，要在一次插入中维护两份派生状态：一个是根对象里的缓存地址，另一个是各业务节点里的摘要。rb_insert_augmented_cached 只按 newleft 写最左槽后调用增强插入。rb_add_augmented_cached 才把搜索、挂接和传播串起来：搜索维护 link/parent/leftmost，向右后 leftmost 变 false；挂接后传播从 parent 开始，所以叶子摘要必须在调用前有效。这个辅助插入函数不拒绝等价键，返回 NULL 只说明新节点不是最左，不代表插入失败。suboptimal 注释针对路径维护策略，不允许省略传播。

```c
/**
 * rb_insert_augmented_cached - 更新最左缓存后进入增强插入收尾。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
static inline void
rb_insert_augmented_cached(struct rb_node *node,
			   struct rb_root_cached *root, bool newleft,
			   const struct rb_augment_callbacks *augment)
{
	if (newleft)
		root->rb_leftmost = node;
	rb_insert_augmented(node, &root->rb_root, augment);
}

/** 仓库补充：搜索、挂接后从 parent 传播，再执行缓存与增强插入收尾。 */
static __always_inline struct rb_node *
rb_add_augmented_cached(struct rb_node *node, struct rb_root_cached *tree,
			bool (*less)(struct rb_node *, const struct rb_node *),
			const struct rb_augment_callbacks *augment)
{
	struct rb_node **link = &tree->rb_root.rb_node;
	struct rb_node *parent = NULL;
	bool leftmost = true;

	while (*link) {
		parent = *link;
		if (less(node, parent)) {
			link = &parent->rb_left;
		} else {
			link = &parent->rb_right;
			leftmost = false;
		}
	}

	rb_link_node(node, parent, link);
	augment->propagate(parent, NULL); /* suboptimal */
	rb_insert_augmented_cached(node, tree, leftmost, augment);

	return leftmost ? node : NULL;
}
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。

把模板和包装放回[增强状态关系图](../../../navigation/P09_子树摘要与增强回调导读.md#9.1_内核提供事件而业务定义摘要)：回调表是共同的函数入口，真正被更新的摘要分散在各个业务对象里。1.8/1.9 对应 A2 的上行计算与 A3 的局部移交；1.10/1.11 组织 A1～A3；1.12/1.13 组织 A5。它们复用[同一轮时序](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，并没有另起一套后台维护流程。

修改模板时，应先拿同一组对象比较“重新遍历整棵子树算出的值”与“缓存摘要”，再检查以下分歧；只验证红黑颜色无法发现摘要错误。

| 修改位置 | 必须同时成立的条件 | 应检查的分支 |
| --- | --- | --- |
| propagate 与重算器 | 子摘要先有效；返回 true 确实表示祖先结果无需再变；stop 不被更新 | 值变化继续上行、值不变早停、到达 stop |
| copy 与 rotate | copy 只准备接替摘要；rotate 的整体值可按对象集合移交，再重算下沉端 | 深后继/直接后继、内侧与外侧旋转 |
| 最大值模板 | 原始值和摘要类型相容；空孩子不提供虚构的零值；叶子已初始化 | 负值、最大值删除、相同最大值仍存在 |
| 插入与缓存包装 | 叶子、祖先摘要、拓扑及最左地址在同一保护窗口完成 | 不旋转插入、空树插入、非最左插入 |
| 删除包装 | 先按旧拓扑找后继，结构删除之后再按需修复颜色；普通/增强返回类型不同 | 删除最左/非最左/最后节点及零旋转路径 |

独立检查的具体方法见[有界快照检查器](../../../../../../knowledge/kernel/data_structures/红黑树_rb-tree/P46_独立验证树形与派生状态.md#46.10.1_运行有界快照检查器)。这些模板与包装都不自动提供锁、引用或回收等待，摘要检查通过也不能证明并发寿命协议正确。


## 1.12\_增强删除的两段收尾

__rb_erase_augmented 已在 1.3 唯一展开；返回的 rebalance 是缺黑父槽上下文，不是被删对象地址。仅在非空时调用颜色修复，把同组 rotate 交给它。最终返回才形成 A5 的结构与摘要稳定点；内联属性与具体编译器决策共同影响机器码大小。

```c
/**
 * rb_erase_augmented - 先结构摘除与传播，再在需要时接上带旋转回调的颜色修复。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
static __always_inline void
rb_erase_augmented(struct rb_node *node, struct rb_root *root,
		   const struct rb_augment_callbacks *augment)
{
	struct rb_node *rebalance = __rb_erase_augmented(node, root, augment);
	if (rebalance)
		__rb_erase_color(rebalance, root, augment->rotate);
}
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。


## 1.13\_增强删除同时维护最左缓存

额外缓存槽不由聚合回调维护。这里先改最左入口，随后修改树和摘要，三组字段需要同一个外部保护窗口。它返回 void，不能套用普通 rb_erase_cached 的返回约定。

```c
/**
 * rb_erase_augmented_cached - 若删中最左节点，先在旧拓扑求后继，再执行增强删除。
 *
 * 仓库补充的中文 Doxygen 阅读说明，非上游原文。
 * 上游位置：include/linux/rbtree_augmented.h。
 */
static __always_inline void
rb_erase_augmented_cached(struct rb_node *node, struct rb_root_cached *root,
			  const struct rb_augment_callbacks *augment)
{
	if (root->rb_leftmost == node)
		root->rb_leftmost = rb_next(node);
	rb_erase_augmented(node, &root->rb_root, augment);
}
```

对应[增强 A0～A5](../../../navigation/P09_子树摘要与增强回调导读.md#9.2_沿A0到A5维护同一份摘要)，版本与入口见[总索引](../../../navigation/P01_Linux_6.12_rbtree源码阅读索引.md#1.1_固定提交与阅读边界)。
