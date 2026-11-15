#include <stdio.h>

/* 声明调用接口，具体函数体位于另一个编译单元。 */
int read_answer(void);

int main(void)
{
    printf("answer=%d\n", read_answer());
    return 0;
}
