/* 同一颗核先运行接收中断，再用余下的时间消费软件队列。 */
#include <assert.h>
#include <stdio.h>

enum { fifo_size = 16, queue_size = 8, slots = 8, rounds = 8 };

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static void run(int burst, int per_irq, int budget)
{
    assert(burst >= 0 && per_irq > 0 && budget > 0 && budget <= slots);
    int fifo = 0, queue = 0, accepted = 0, reads = 0;
    int queued = 0, done = 0, irqs = 0;

    for (int i = 1; i <= rounds; ++i) {
        /* 本轮的输入先到。硬件只保留放得下的字节。 */
        int saved = smaller(burst, fifo_size - fifo);
        fifo += saved;
        accepted += saved;

        /* 轮初拿到一份额度。中断返回后若仍能接收，先再次进入。 */
        int left = budget;
        while (fifo > 0 && left > 0) {
            ++irqs;
            int take = smaller(fifo, smaller(per_irq, left));
            fifo -= take;
            reads += take;
            left -= take;

            /* 软件队列已满时，读出后放不下的字节会丢失。 */
            int put = smaller(take, queue_size - queue);
            queue += put;
            queued += put;
        }

        /* 同一轮内再次进入不会重置额度。余下的时间供应用取数。 */
        int spent = budget - left;
        int used = smaller(queue, slots - spent);
        queue -= used;
        done += used;
        assert(spent + used <= slots);

        /* 从空队列开始，每轮都应当对得上。 */
        assert(accepted == reads + fifo);
        assert(queued == done + queue);
        assert(reads >= queued && i * burst >= accepted);
    }
    printf("%d %d %d | %d %d %d | %d %d %d | %d %d %d\n",
           burst, per_irq, budget, irqs, accepted, rounds * burst - accepted,
           reads, queued, reads - queued, done, fifo, queue);
}

int main(void)
{
    puts("到达 单次 整轮 | 中断 硬收 硬丢 | 读出 入队 软丢 | 消费 硬余 软余");
    run(4, 8, 8);   /* 轻载，每轮恰能完成四个字节 */
    run(10, 8, 8);  /* 只提高到达量 */
    run(10, 4, 8);  /* 只缩短每次中断，允许连续进入 */
    run(10, 4, 4);  /* 再限制整轮接收时间，给消费者留下四格 */
    return 0;
}
