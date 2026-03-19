#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "evaluate.h"

extern void candidate_sort(int *arr, size_t n);

/* Generate pathological patterns */
void generate_median_killer(int *arr, int n) {
    /* Organ pipe variant that defeats median-of-3 */
    for (int i = 0; i < n/2; i++) {
        arr[i] = i;
        arr[n-1-i] = i;
    }
}

void generate_sparse_outliers(int *arr, int n) {
    /* Mostly zeros with few large outliers */
    for (int i = 0; i < n; i++) {
        arr[i] = 0;
    }
    /* Place max values at strategic positions */
    if (n > 10) {
        arr[n/4] = 2000000000;
        arr[n/2] = 2000000001;  
        arr[3*n/4] = 2000000002;
    }
}

void generate_sqrt_killer(int *arr, int n) {
    /* Pattern designed to fool sqrt(N) sampling */
    for (int i = 0; i < n; i++) {
        if (i < n/2) {
            arr[i] = 1;  /* First half all 1s */
        } else {
            arr[i] = 1000000 + i;  /* Second half large distinct values */
        }
    }
}

void generate_radix_adversary(int *arr, int n) {
    /* Values that make radix sort do maximum work */
    for (int i = 0; i < n; i++) {
        arr[i] = ((i & 0xFF) << 24) | ((i & 0xFF00) << 8) | 
                 ((i & 0xFF0000) >> 8) | ((i & 0xFF000000) >> 24);
    }
}

double time_sort(int *arr, int n) {
    int *copy = malloc(n * sizeof(int));
    memcpy(copy, arr, n * sizeof(int));
    
    clock_t start = clock();
    candidate_sort(copy, n);
    clock_t end = clock();
    
    /* Verify correctness */
    for (int i = 1; i < n; i++) {
        if (copy[i] < copy[i-1]) {
            printf("ERROR: Sort failed on adversarial input!\n");
            free(copy);
            return -1;
        }
    }
    
    free(copy);
    return (double)(end - start) / CLOCKS_PER_SEC * 1000.0; /* ms */
}

int main() {
    int sizes[] = {1000, 10000, 100000};
    int num_sizes = 3;
    
    printf("=== ADVERSARIAL TESTING ===\n\n");
    
    for (int s = 0; s < num_sizes; s++) {
        int n = sizes[s];
        int *arr = malloc(n * sizeof(int));
        
        printf("Size: %d\n", n);
        
        /* Test median killer */
        generate_median_killer(arr, n);
        double t1 = time_sort(arr, n);
        printf("  Median killer: %.2f ms\n", t1);
        
        /* Test sparse outliers */
        generate_sparse_outliers(arr, n);  
        double t2 = time_sort(arr, n);
        printf("  Sparse outliers: %.2f ms\n", t2);
        
        /* Test sqrt killer */
        generate_sqrt_killer(arr, n);
        double t3 = time_sort(arr, n);
        printf("  Sqrt killer: %.2f ms\n", t3);
        
        /* Test radix adversary */
        generate_radix_adversary(arr, n);
        double t4 = time_sort(arr, n);
        printf("  Radix adversary: %.2f ms\n", t4);
        
        /* Random baseline for comparison */
        for (int i = 0; i < n; i++) {
            arr[i] = rand() % 1000000;
        }
        double t_baseline = time_sort(arr, n);
        printf("  Random baseline: %.2f ms\n", t_baseline);
        
        if (t_baseline > 0) {
            printf("  Slowdown ratios: %.1fx %.1fx %.1fx %.1fx\n\n", 
                   t1/t_baseline, t2/t_baseline, t3/t_baseline, t4/t_baseline);
        }
        
        free(arr);
    }
    
    return 0;
}