// SPDX-License-Identifier: GPL-2.0+
/** @file 通过真实命令登记与 misc 接口观察绑定、探测和操作。 */
#include <common.h>
#include <command.h>
#include <dm.h>
#include <dm/uclass-internal.h>
#include <misc.h>

/** @brief 只查已绑定实例并打印激活位，不触发探测或读取私有区。 */
static int
note_counter_status(void)
{
    struct udevice* dev;
    int             ret = uclass_find_device_by_name(UCLASS_MISC, "note-counter", &dev);

    if (ret) {
        printf("note_counter: find failed=%d\n", ret);
        return CMD_RET_FAILURE;
    }
    printf("note_counter: bound=1 active=%u\n", !!device_active(dev));
    return CMD_RET_SUCCESS;
}

/** @brief 先通过 get 保证探测成功，再经公共操作表读一个 u32。 */
static int
note_counter_read_command(void)
{
    struct udevice* dev;
    u32             value;
    int             ret = uclass_get_device_by_name(UCLASS_MISC, "note-counter", &dev);

    if (ret) {
        printf("note_counter: get failed=%d\n", ret);
        return CMD_RET_FAILURE;
    }
    ret = misc_read(dev, 0, &value, sizeof(value));
    if (ret != (int) sizeof(value)) {
        printf("note_counter: read failed=%d\n", ret);
        return CMD_RET_FAILURE;
    }
    printf("note_counter: value=%u\n", value);
    return CMD_RET_SUCCESS;
}

/** @brief 检查子命令；错误输入不触发设备操作。 */
static int
do_note_counter(struct cmd_tbl* cmdtp, int flag,
                int argc, char* const argv[])
{
    (void) cmdtp;
    (void) flag;
    if (argc != 2)
        return CMD_RET_USAGE;
    if (!strcmp(argv[1], "status"))
        return note_counter_status();
    if (!strcmp(argv[1], "read"))
        return note_counter_read_command();
    return CMD_RET_USAGE;
}

U_BOOT_CMD(note_counter, 2, 0, do_note_counter,
           "inspect the tutorial counter", "status | read");
