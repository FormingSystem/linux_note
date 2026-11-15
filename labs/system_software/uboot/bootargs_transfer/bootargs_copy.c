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
