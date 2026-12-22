/* 同一颗核先运行接收中断，再用余下的时间消费软件队列。 */
#include <assert.h>
#include <stdio.h>

enum { fifo_size = 16, queue_size = 8, slots = 8, rounds = 8 };

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static void run(int burst, int budget)
{
    int fifo = 0, queue = 0, accepted = 0, reads = 0;
    int queued = 0, done = 0, irqs = 0;

    for (int i = 1; i <= rounds; ++i) {
        /* 本轮的输入先到。硬件只保留放得下的字节。 */
        int saved = smaller(burst, fifo_size - fifo);
        fifo += saved;
        accepted += saved;

        /* 取数和尝试入队合用一格。软件队列已满就丢掉刚读的字节。 */
        int take = smaller(fifo, budget);
        if (take > 0)
            ++irqs;
        fifo -= take;
        reads += take;
        int put = smaller(take, queue_size - queue);
        queue += put;
        queued += put;

        /* 预算用尽后，本轮不再接收中断。消费一个字节用一格。 */
        int used = smaller(queue, slots - take);
        queue -= used;
        done += used;

        /* 从空队列开始，每轮都应当对得上。 */
        assert(accepted == reads + fifo);
        assert(queued == done + queue);
        assert(reads >= queued && i * burst >= accepted);
    }
    printf("%d %d | %d %d %d | %d %d %d | %d %d %d\n",
           burst, budget, irqs, accepted, rounds * burst - accepted,
           reads, queued, reads - queued, done, fifo, queue);
}

int main(void)
{
    puts("每轮 预算 | 中断 硬收 硬丢 | 读出 入队 软丢 | 消费 硬余 软余");
    run(4, 8);   /* 轻载，每轮恰能完成四个字节 */
    run(10, 8);  /* 只提高到达量 */
    run(10, 4);  /* 只改时间分配，给消费者留出四格 */
    return 0;
}
