// SPDX-License-Identifier: GPL-2.0+
/** @file 以真实 U-Boot DM 生命周期观察一个纯软件计数器。 */
#include <common.h>
#include <dm.h>
#include <misc.h>
#include <linux/errno.h>

/** @brief 从设备树取得、每个设备实例独有的初始配置。 */
struct note_counter_plat {
    u32 start_value; /**< 第一次探测时采用的初值。 */
};

/** @brief 每个设备独有的运行状态，由 DM 分配。 */
struct note_counter_priv {
    u32 value;      /**< 下一次读取返回的数值，按 u32 规则回绕。 */
    u32 read_count; /**< 成功读取次数，用于观察状态连续性。 */
};

/** @brief 把本设备节点的 start-value 转成平台配置，缺省为 7。 */
static int
note_counter_of_to_plat(struct udevice* dev)
{
    struct note_counter_plat* plat = dev_get_plat(dev);

    plat->start_value = dev_read_u32_default(dev, "start-value", 7);
    printf("note_counter: of_to_plat start=%u\n", plat->start_value);
    return 0;
}

/** @brief 探测时建立运行初值；这里没有 MMIO 或真实时钟操作。 */
static int
note_counter_probe(struct udevice* dev)
{
    const struct note_counter_plat* plat = dev_get_plat(dev);
    struct note_counter_priv*       priv = dev_get_priv(dev);

    priv->value      = plat->start_value;
    priv->read_count = 0;
    printf("note_counter: probe start=%u\n", priv->value);
    return 0;
}

/**
 * @brief 读取并推进一个已探测设备的计数状态。
 * @param dev 已探测的设备，私有区由调用期间的 DM 生命周期保证。
 * @param offset 本实验只接受 0。
 * @param buf 调用者拥有的可写缓冲区，至少 size 字节。
 * @param size 必须等于一个 u32 的大小。
 * @return 成功返回复制字节数，参数不符返回 -EINVAL 且不推进状态。
 */
static int
note_counter_read(struct udevice* dev, int offset, void* buf, int size)
{
    struct note_counter_priv* priv = dev_get_priv(dev);
    u32                       value;

    if (offset != 0 || !buf || size != (int) sizeof(value))
        return -EINVAL;
    value = priv->value;
    memcpy(buf, &value, sizeof(value));
    priv->value++;
    priv->read_count++;
    printf("note_counter: read_count=%u\n", priv->read_count);
    return sizeof(value);
}

/** @brief misc 操作表；命令通过公共 misc_read 进入这里。 */
static const struct misc_ops note_counter_ops = {
    .read = note_counter_read,
};

/** @brief 教学设备的匹配表，不是某个真实器件的上游 binding。 */
static const struct udevice_id note_counter_ids[] = {
    { .compatible = "linux-note,note-counter" },
    {}
};

U_BOOT_DRIVER(note_counter) = {
    .name       = "note_counter",
    .id         = UCLASS_MISC,
    .of_match   = note_counter_ids,
    .of_to_plat = note_counter_of_to_plat,
    .probe      = note_counter_probe,
    .ops        = &note_counter_ops,
    .plat_auto  = sizeof(struct note_counter_plat),
    .priv_auto  = sizeof(struct note_counter_priv),
};
