#include "funcoes.h"

#include <stdio.h>

int main(void) {
    int b = 0, dst = 0, src = 7, q = 0, r = 0;
    fn_ex2(5, &b);
    fn_ex3(&dst, &src);
    fn_ex5(10, 3, &q, &r);

    printf("fn_ex1(10, 3) = %d\n", fn_ex1(10, 3));
    printf("fn_ex2(5, &b) -> b = %d\n", b);
    printf("fn_ex3(&dst, &7) -> dst = %d\n", dst);
    printf("fn_ex4(5, 2) + fn_ex4(2, 2) = %d\n", fn_ex4(5, 2) + fn_ex4(2, 2));
    printf("fn_ex5(10, 3) -> q=%d, r=%d\n", q, r);
    return 0;
}
