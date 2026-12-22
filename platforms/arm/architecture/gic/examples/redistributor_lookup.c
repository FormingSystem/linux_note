/* 用两段已知的寄存器快照验证匹配过程，不访问真实硬件。 */
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

struct rd_region {
    uint32_t base;
    size_t count;
    const uint64_t *typer;
};

static uint32_t affinity(uint64_t mpidr)
{
    /* Aff3 位于 39:32。跳过 31:24，再合入其余三级坐标。 */
    return (uint32_t)((mpidr >> 8) & 0xff000000u) |
           (uint32_t)(mpidr & 0x00ffffffu);
}

int main(void)
{
    const uint64_t first[] = {0x0000000000000000ULL, 0x0000010200000110ULL};
    const uint64_t second[] = {0x0100010200000210ULL};
    const struct rd_region regions[] = {
        {0x10000000u, 2, first}, {0x20000000u, 1, second}
    };
    const uint32_t wanted = affinity(0x0000000180000102ULL);
    uint32_t rd = 0;
    unsigned matches = 0;

    for (size_t i = 0; i < sizeof regions / sizeof regions[0]; ++i) {
        const struct rd_region *region = &regions[i];
        for (size_t j = 0; j < region->count; ++j) {
            uint64_t value = region->typer[j];
            uint32_t addr = region->base + (uint32_t)j * 0x20000u;
            if ((uint32_t)(value >> 32) == wanted) {
                rd = addr;
                ++matches;
            }
            /* 先比较本页。Last 只结束当前这一段。 */
            if ((value & 0x10u) != 0)
                break;
        }
    }
    if (matches != 1) {
        printf("匹配数=%u，停止配置\n", matches);
        return 1;
    }
    printf("坐标=%08" PRIx32 " 控制页=%08" PRIx32
           " 置使能地址=%08" PRIx32 " 写值=%08" PRIx32 "\n",
           wanted, rd, rd + 0x10100u, (uint32_t)1 << 27);
    return 0;
}
