/*
 * adversarial.c - Adversarial input generators for testing sort algorithms
 * 
 * Based on BENCHMARKING_RESEARCH.md findings:
 * - McIlroy median-of-3 killer
 * - Pipe organ pattern  
 * - Anti-qsort pattern
 * - Additional pathological cases
 *
 * Compile: gcc -O2 -o adversarial adversarial.c -lm
 * Usage: ./adversarial <pattern> <size>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <time.h>

/* Generate McIlroy's median-of-3 killer pattern */
void generate_median_of_3_killer(int *arr, size_t n) {
    /* Classic "organ pipe" variant that defeats median-of-3 */
    size_t mid = n / 2;
    
    /* Ascending to middle */
    for (size_t i = 0; i < mid; i++) {
        arr[i] = (int)(i * 2 + 1);  /* Odd numbers: 1, 3, 5, ... */
    }
    
    /* Descending from middle */
    for (size_t i = mid; i < n; i++) {
        arr[i] = (int)((n - i) * 2);  /* Even numbers: ..., 6, 4, 2 */
    }
    
    printf("# Generated median-of-3 killer: [1,3,5,...,%d,%d,...,4,2]\n", 
           arr[mid-1], arr[mid]);
}

/* Generate pipe organ pattern (defeats many pivot selection schemes) */
void generate_pipe_organ(int *arr, size_t n) {
    size_t mid = n / 2;
    
    /* Values increase to middle, then decrease */
    for (size_t i = 0; i < mid; i++) {
        arr[i] = (int)i;
    }
    arr[mid] = (int)mid;  /* Peak */
    for (size_t i = mid + 1; i < n; i++) {
        arr[i] = (int)(n - i);
    }
    
    printf("# Generated pipe organ: [0,1,2,...,%zu,...,2,1,0]\n", mid);
}

/* Generate sawtooth pattern (tests run detection) */
void generate_sawtooth(int *arr, size_t n, int period) {
    for (size_t i = 0; i < n; i++) {
        arr[i] = (int)(i % period);
    }
    
    printf("# Generated sawtooth with period %d\n", period);
}

/* Generate almost-sorted with poison elements */
void generate_poison_sorted(int *arr, size_t n, int poison_count) {
    /* Sorted base */
    for (size_t i = 0; i < n - poison_count; i++) {
        arr[i] = (int)i;
    }
    
    /* Random poison elements at end */
    srand((unsigned int)time(NULL));
    for (size_t i = n - poison_count; i < n; i++) {
        arr[i] = rand() % (int)n;
    }
    
    printf("# Generated poison sorted: %zu sorted + %d random\n", 
           n - poison_count, poison_count);
}

/* Generate all-equal with single outlier */
void generate_equal_with_outlier(int *arr, size_t n, int outlier_pos) {
    int base_val = 42;
    int outlier_val = 999;
    
    for (size_t i = 0; i < n; i++) {
        arr[i] = base_val;
    }
    
    if (outlier_pos >= 0 && outlier_pos < (int)n) {
        arr[outlier_pos] = outlier_val;
    }
    
    printf("# Generated all-equal (%d) with outlier %d at position %d\n",
           base_val, outlier_val, outlier_pos);
}

/* Generate anti-quicksort pattern using recursive construction */
void generate_anti_quicksort(int *arr, size_t n) {
    /* Simplified McIlroy technique - assign values to force bad partitions */
    
    /* Start with identity permutation */
    for (size_t i = 0; i < n; i++) {
        arr[i] = (int)i;
    }
    
    /* Apply transformations that tend to defeat quicksort pivot selection */
    size_t mid = n / 2;
    
    /* Move median to end (bad for median-of-3) */
    int temp = arr[mid];
    arr[mid] = arr[n-1];
    arr[n-1] = temp;
    
    /* Ensure first element is always smaller than "median" */
    if (arr[0] > arr[n-1]) {
        temp = arr[0];
        arr[0] = arr[n-1];
        arr[n-1] = temp;
    }
    
    printf("# Generated anti-quicksort pattern (simplified McIlroy)\n");
}

/* Generate pattern with many duplicates */
void generate_many_duplicates(int *arr, size_t n, int unique_count) {
    if (unique_count <= 0) unique_count = 1;
    if (unique_count > (int)n) unique_count = (int)n;
    
    /* Fill with cyclic pattern of unique values */
    for (size_t i = 0; i < n; i++) {
        arr[i] = (int)(i % unique_count);
    }
    
    /* Shuffle to make it interesting */
    srand((unsigned int)time(NULL));
    for (size_t i = n - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
    
    printf("# Generated many duplicates: %zu elements, %d unique values\n", 
           n, unique_count);
}

/* Generate worst-case for radix sort (pathological bit patterns) */
void generate_radix_killer(int *arr, size_t n) {
    /* Pattern where each radix pass is forced to scatter maximally */
    for (size_t i = 0; i < n; i++) {
        /* Interleave bits to spread across all buckets in each pass */
        uint32_t v = 0;
        uint32_t pos = (uint32_t)i;
        
        /* Bit-reverse position to spread across bytes */
        for (int bit = 0; bit < 8; bit++) {
            if (pos & (1u << bit)) {
                v |= (1u << (31 - bit));
            }
        }
        
        /* Convert to signed integer */
        arr[i] = (int)v;
    }
    
    printf("# Generated radix sort killer (bit-scattered pattern)\n");
}

void print_usage(const char *prog) {
    printf("Usage: %s <pattern> <size> [param]\n", prog);
    printf("Patterns:\n");
    printf("  m3killer      - McIlroy median-of-3 killer\n");
    printf("  pipe_organ    - Pipe organ pattern\n");
    printf("  sawtooth      - Sawtooth pattern [param=period]\n");
    printf("  poison        - Almost sorted with poison [param=poison_count]\n");
    printf("  equal_outlier - All equal with outlier [param=outlier_pos]\n");
    printf("  anti_qsort    - Anti-quicksort pattern\n");
    printf("  duplicates    - Many duplicates [param=unique_count]\n");
    printf("  radix_killer  - Radix sort killer\n");
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }
    
    const char *pattern = argv[1];
    size_t n = (size_t)atoi(argv[2]);
    int param = (argc > 3) ? atoi(argv[3]) : 0;
    
    if (n == 0 || n > 10000000) {
        fprintf(stderr, "Invalid size: %zu (must be 1-10000000)\n", n);
        return 1;
    }
    
    int *arr = malloc(n * sizeof(int));
    if (!arr) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    
    if (strcmp(pattern, "m3killer") == 0) {
        generate_median_of_3_killer(arr, n);
    } else if (strcmp(pattern, "pipe_organ") == 0) {
        generate_pipe_organ(arr, n);
    } else if (strcmp(pattern, "sawtooth") == 0) {
        int period = param > 0 ? param : 10;
        generate_sawtooth(arr, n, period);
    } else if (strcmp(pattern, "poison") == 0) {
        int poison_count = param > 0 ? param : 5;
        if (poison_count > (int)n) poison_count = (int)n;
        generate_poison_sorted(arr, n, poison_count);
    } else if (strcmp(pattern, "equal_outlier") == 0) {
        int outlier_pos = param >= 0 ? param : (int)n/2;
        generate_equal_with_outlier(arr, n, outlier_pos);
    } else if (strcmp(pattern, "anti_qsort") == 0) {
        generate_anti_quicksort(arr, n);
    } else if (strcmp(pattern, "duplicates") == 0) {
        int unique_count = param > 0 ? param : (int)sqrt(n);
        generate_many_duplicates(arr, n, unique_count);
    } else if (strcmp(pattern, "radix_killer") == 0) {
        generate_radix_killer(arr, n);
    } else {
        fprintf(stderr, "Unknown pattern: %s\n", pattern);
        print_usage(argv[0]);
        free(arr);
        return 1;
    }
    
    /* Output the array */
    printf("# Array size: %zu\n", n);
    for (size_t i = 0; i < n; i++) {
        printf("%d", arr[i]);
        if (i < n - 1) printf(" ");
    }
    printf("\n");
    
    free(arr);
    return 0;
}