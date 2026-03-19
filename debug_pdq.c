#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Simple debugging version of pdqsort */
void pdq_sort(int *arr, size_t n);

int main() {
    int test[] = {5, 3, 8, 1, 9, 2, 4, 7, 6};
    int expected[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    size_t n = 9;
    
    printf("Before: ");
    for (size_t i = 0; i < n; i++) printf("%d ", test[i]);
    printf("\n");
    
    pdq_sort(test, n);
    
    printf("After:  ");
    for (size_t i = 0; i < n; i++) printf("%d ", test[i]);
    printf("\n");
    
    if (memcmp(test, expected, n * sizeof(int)) == 0) {
        printf("PASS\n");
        return 0;
    } else {
        printf("FAIL\n");
        return 1;
    }
}