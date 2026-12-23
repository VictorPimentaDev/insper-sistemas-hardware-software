#include "condicionais.h"

#include <stdio.h>

int main(void) {
    int lt = 0, eq = 0, gt = 0;
    comb_ex3(3, 5, &lt, &eq, &gt);
    printf("cond_ex1(11)=%d cond_ex2(5,10)=%d cond_ex3(5,2)=%d\n",
           cond_ex1(11), cond_ex2(5, 10), cond_ex3(5, 2));
    printf("cond_fun4(1,7)=%ld cond_ex5(3,-1)=%ld cond_ex6(5,2)=%d\n",
           cond_fun4(1, 7), cond_ex5(3, -1), cond_ex6(5, 2));
    printf("comb_ex1(2,3,4)=%d comb_ex2(3,5)=%ld comb_ex3(3,5)=(%d,%d,%d)\n",
           comb_ex1(2, 3, 4), comb_ex2(3, 5), lt, eq, gt);
    printf("comb_ex4(20,'A')=%d comb_ex4(15,'Z')=%d comb_ex4(20,'C')=%d\n",
           comb_ex4(20, 'A'), comb_ex4(15, 'Z'), comb_ex4(20, 'C'));
    return 0;
}
