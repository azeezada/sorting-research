/*
 * baselines.c — Reference Sorting Implementations (DO NOT MODIFY)
 * ================================================================
 * Study these for ideas. These are well-known algorithms implemented
 * cleanly in C. The agent's goal is to beat qsort by combining and
 * improving on these approaches.
 *
 * Compile standalone: cc -O2 -o baselines baselines.c -lm
 * (includes a main() that verifies all baselines)
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

/* ============================================================
 * INSERTION SORT — O(n²) but excellent for small arrays
 * Best case: O(n) on nearly sorted. Very low overhead.
 * Used as base case in most hybrid sorts (typically n ≤ 16-32).
 * ============================================================ */

static void insertion_sort(int *arr, size_t n) {
    for (size_t i = 1; i < n; i++) {
        int key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j - 1] > key) {
            arr[j] = arr[j - 1];
            j--;
        }
        arr[j] = key;
    }
}

/* ============================================================
 * HEAPSORT — O(n log n) worst case guaranteed. In-place.
 * Poor cache behavior (random access pattern in heap).
 * Used as fallback in introsort when quicksort degrades.
 * ============================================================ */

static void sift_down(int *arr, size_t start, size_t end) {
    size_t root = start;
    while (2 * root + 1 <= end) {
        size_t child = 2 * root + 1;
        if (child + 1 <= end && arr[child] < arr[child + 1])
            child++;
        if (arr[root] < arr[child]) {
            int tmp = arr[root]; arr[root] = arr[child]; arr[child] = tmp;
            root = child;
        } else {
            return;
        }
    }
}

static void heap_sort(int *arr, size_t n) {
    if (n <= 1) return;
    /* Build max heap */
    for (size_t i = n / 2; i > 0; i--)
        sift_down(arr, i - 1, n - 1);
    /* Extract */
    for (size_t end = n - 1; end > 0; end--) {
        int tmp = arr[0]; arr[0] = arr[end]; arr[end] = tmp;
        sift_down(arr, 0, end - 1);
    }
}

/* ============================================================
 * QUICKSORT — O(n log n) average, O(n²) worst.
 * Median-of-three pivot selection.
 * Insertion sort for small subarrays.
 * ============================================================ */

static inline size_t median3(int *arr, size_t a, size_t b, size_t c) {
    if (arr[a] < arr[b]) {
        if (arr[b] < arr[c]) return b;
        return (arr[a] < arr[c]) ? c : a;
    } else {
        if (arr[a] < arr[c]) return a;
        return (arr[b] < arr[c]) ? c : b;
    }
}

static void quicksort_impl(int *arr, size_t lo, size_t hi) {
    while (hi - lo > 16) {
        /* Median-of-three pivot */
        size_t mid = lo + (hi - lo) / 2;
        size_t piv_idx = median3(arr, lo, mid, hi);
        int pivot = arr[piv_idx];
        arr[piv_idx] = arr[hi]; arr[hi] = pivot;

        size_t i = lo, j = hi - 1;
        for (;;) {
            while (arr[i] < pivot) i++;
            while (j > lo && arr[j] > pivot) j--;
            if (i >= j) break;
            int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
            i++; j--;
        }
        arr[hi] = arr[i]; arr[i] = pivot;

        /* Recurse on smaller partition, loop on larger */
        if (i - lo < hi - i) {
            if (i > lo) quicksort_impl(arr, lo, i - 1);
            lo = i + 1;
        } else {
            if (i < hi) quicksort_impl(arr, i + 1, hi);
            hi = (i > 0) ? i - 1 : 0;
            if (i == 0) break;
        }
    }
    /* Insertion sort for small range */
    for (size_t i = lo + 1; i <= hi; i++) {
        int key = arr[i];
        size_t j = i;
        while (j > lo && arr[j - 1] > key) {
            arr[j] = arr[j - 1];
            j--;
        }
        arr[j] = key;
    }
}

static void quick_sort(int *arr, size_t n) {
    if (n <= 1) return;
    quicksort_impl(arr, 0, n - 1);
}

/* ============================================================
 * MERGE SORT — O(n log n) all cases. Stable. O(n) extra space.
 * Excellent cache behavior on merge phase.
 * ============================================================ */

static void merge(int *arr, int *tmp, size_t lo, size_t mid, size_t hi) {
    memcpy(tmp + lo, arr + lo, (hi - lo + 1) * sizeof(int));
    size_t i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        if (tmp[i] <= tmp[j])
            arr[k++] = tmp[i++];
        else
            arr[k++] = tmp[j++];
    }
    while (i <= mid) arr[k++] = tmp[i++];
    /* remaining j elements already in place */
}

static void merge_sort_impl(int *arr, int *tmp, size_t lo, size_t hi) {
    if (hi - lo < 16) {
        /* Insertion sort base case */
        for (size_t i = lo + 1; i <= hi; i++) {
            int key = arr[i];
            size_t j = i;
            while (j > lo && arr[j - 1] > key) {
                arr[j] = arr[j - 1];
                j--;
            }
            arr[j] = key;
        }
        return;
    }
    size_t mid = lo + (hi - lo) / 2;
    merge_sort_impl(arr, tmp, lo, mid);
    merge_sort_impl(arr, tmp, mid + 1, hi);
    /* Skip merge if already sorted */
    if (arr[mid] <= arr[mid + 1]) return;
    merge(arr, tmp, lo, mid, hi);
}

static void merge_sort(int *arr, size_t n) {
    if (n <= 1) return;
    int *tmp = malloc(n * sizeof(int));
    if (!tmp) return;
    merge_sort_impl(arr, tmp, 0, n - 1);
    free(tmp);
}

/* ============================================================
 * INTROSORT — Quicksort + Heapsort + Insertion Sort
 * O(n log n) worst case guaranteed. Used in C++ std::sort.
 * ============================================================ */

static void introsort_heap(int *arr, size_t lo, size_t hi) {
    size_t n = hi - lo + 1;
    /* Build max heap in subarray */
    for (size_t i = n / 2; i > 0; i--) {
        size_t root = i - 1;
        while (2 * root + 1 < n) {
            size_t child = 2 * root + 1;
            if (child + 1 < n && arr[lo + child] < arr[lo + child + 1])
                child++;
            if (arr[lo + root] < arr[lo + child]) {
                int tmp = arr[lo + root]; arr[lo + root] = arr[lo + child]; arr[lo + child] = tmp;
                root = child;
            } else break;
        }
    }
    for (size_t end = n - 1; end > 0; end--) {
        int tmp = arr[lo]; arr[lo] = arr[lo + end]; arr[lo + end] = tmp;
        size_t root = 0;
        while (2 * root + 1 < end) {
            size_t child = 2 * root + 1;
            if (child + 1 < end && arr[lo + child] < arr[lo + child + 1])
                child++;
            if (arr[lo + root] < arr[lo + child]) {
                int t = arr[lo + root]; arr[lo + root] = arr[lo + child]; arr[lo + child] = t;
                root = child;
            } else break;
        }
    }
}

static void introsort_impl(int *arr, size_t lo, size_t hi, int depth) {
    size_t n = hi - lo + 1;
    if (n <= 16) {
        for (size_t i = lo + 1; i <= hi; i++) {
            int key = arr[i];
            size_t j = i;
            while (j > lo && arr[j - 1] > key) {
                arr[j] = arr[j - 1];
                j--;
            }
            arr[j] = key;
        }
        return;
    }
    if (depth == 0) {
        introsort_heap(arr, lo, hi);
        return;
    }

    size_t mid = lo + (hi - lo) / 2;
    size_t piv_idx = median3(arr, lo, mid, hi);
    int pivot = arr[piv_idx];
    arr[piv_idx] = arr[hi]; arr[hi] = pivot;

    size_t i = lo, j = hi - 1;
    for (;;) {
        while (arr[i] < pivot) i++;
        while (j > lo && arr[j] > pivot) j--;
        if (i >= j) break;
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        i++; j--;
    }
    arr[hi] = arr[i]; arr[i] = pivot;

    if (i > lo) introsort_impl(arr, lo, i - 1, depth - 1);
    if (i < hi) introsort_impl(arr, i + 1, hi, depth - 1);
}

static void intro_sort(int *arr, size_t n) {
    if (n <= 1) return;
    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;
    introsort_impl(arr, 0, n - 1, depth);
}

/* ============================================================
 * RADIX SORT (LSD, base-256) — O(n * k) for integers.
 * Linear time for fixed-width keys. Excellent when applicable.
 * ============================================================ */

static void radix_sort(int *arr, size_t n) {
    if (n <= 1) return;

    int *buf = malloc(n * sizeof(int));
    if (!buf) return;

    /* Convert to unsigned for correct radix ordering */
    unsigned int *a = (unsigned int *)arr;
    unsigned int *b = (unsigned int *)buf;

    /* Flip sign bit so negatives sort correctly */
    for (size_t i = 0; i < n; i++)
        a[i] ^= 0x80000000u;

    /* 4 passes, 8 bits each */
    for (int shift = 0; shift < 32; shift += 8) {
        size_t count[256] = {0};

        /* Count */
        for (size_t i = 0; i < n; i++)
            count[(a[i] >> shift) & 0xFF]++;

        /* Prefix sum */
        size_t total = 0;
        for (int i = 0; i < 256; i++) {
            size_t c = count[i];
            count[i] = total;
            total += c;
        }

        /* Scatter */
        for (size_t i = 0; i < n; i++) {
            unsigned int byte = (a[i] >> shift) & 0xFF;
            b[count[byte]++] = a[i];
        }

        /* Swap pointers */
        unsigned int *tmp = a; a = b; b = tmp;
    }

    /* Result may be in buf — copy back if needed */
    if (a != (unsigned int *)arr)
        memcpy(arr, a, n * sizeof(int));

    /* Flip sign bit back */
    unsigned int *ua = (unsigned int *)arr;
    for (size_t i = 0; i < n; i++)
        ua[i] ^= 0x80000000u;

    free(buf);
}

/* ============================================================
 * SHELL SORT — Ciura gap sequence. O(n^(4/3)) average.
 * In-place, simple, good for moderate n.
 * ============================================================ */

static void shell_sort(int *arr, size_t n) {
    static const size_t gaps[] = {701, 301, 132, 57, 23, 10, 4, 1};
    for (int g = 0; g < 8; g++) {
        size_t gap = gaps[g];
        if (gap >= n) continue;
        for (size_t i = gap; i < n; i++) {
            int key = arr[i];
            size_t j = i;
            while (j >= gap && arr[j - gap] > key) {
                arr[j] = arr[j - gap];
                j -= gap;
            }
            arr[j] = key;
        }
    }
}

/* ============================================================
 * PDQSORT — Pattern-Defeating Quicksort
 * Branchless partition + pattern detection + equal handling
 * Based on Orson Peters' pdqsort algorithm
 * ============================================================ */

/* Simplified Lomuto partition - more robust */
static size_t partition_simple(int *arr, size_t lo, size_t hi, int pivot) {
    size_t i = lo;
    for (size_t j = lo; j < hi; j++) {
        if (arr[j] < pivot) {
            int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
            i++;
        }
    }
    /* Place pivot */
    int tmp = arr[i]; arr[i] = arr[hi]; arr[hi] = tmp;
    return i;
}

/* Pattern detection for nearly sorted arrays */
static bool is_partial_insertion_sort(int *arr, size_t lo, size_t hi) {
    const size_t max_insertion_elements = 5;
    if (hi - lo + 1 <= max_insertion_elements) return false;
    
    size_t count = 0;
    for (size_t i = lo + 1; i <= hi && count <= max_insertion_elements; i++) {
        if (arr[i] < arr[i-1]) count++;
    }
    return count <= max_insertion_elements;
}

/* Three-way partition for equal elements */
static void partition_equal(int *arr, size_t lo, size_t hi, int pivot, 
                           size_t *eq_begin, size_t *eq_end) {
    size_t i = lo, j = lo, k = hi;
    
    while (j <= k) {
        if (arr[j] < pivot) {
            int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
            i++; j++;
        } else if (arr[j] > pivot) {
            int tmp = arr[j]; arr[j] = arr[k]; arr[k] = tmp;
            k--;
        } else {
            j++;
        }
    }
    *eq_begin = i;
    *eq_end = j - 1;
}

static void pdqsort_impl(int *arr, size_t lo, size_t hi, int depth, bool leftmost) {
    while (hi - lo > 24) {
        if (depth == 0) {
            heap_sort(arr + lo, hi - lo + 1);
            return;
        }
        depth--;

        /* Pattern detection for nearly sorted */
        if (leftmost && is_partial_insertion_sort(arr, lo, hi)) {
            insertion_sort(arr + lo, hi - lo + 1);
            return;
        }

        /* Median-of-3 pivot selection */
        size_t mid = lo + (hi - lo) / 2;
        size_t piv_idx = median3(arr, lo, mid, hi);
        int pivot = arr[piv_idx];
        
        /* Move pivot to end */
        arr[piv_idx] = arr[hi];
        arr[hi] = pivot;

        /* Check for many equal elements */
        size_t eq_begin, eq_end;
        partition_equal(arr, lo, hi, pivot, &eq_begin, &eq_end);
        
        if (eq_end - eq_begin > (hi - lo) / 4) {
            /* Many equal elements - skip them */
            if (eq_begin > lo) pdqsort_impl(arr, lo, eq_begin - 1, depth, leftmost);
            if (eq_end < hi) pdqsort_impl(arr, eq_end + 1, hi, depth, false);
            return;
        }

        /* Regular partition */
        size_t p = partition_simple(arr, lo, hi, pivot);

        /* Recurse on smaller partition first */
        size_t left_size = (p > lo) ? p - lo : 0;
        size_t right_size = (hi > p) ? hi - p : 0;
        
        if (left_size < right_size) {
            if (p > lo) pdqsort_impl(arr, lo, p - 1, depth, leftmost);
            lo = p + 1;
            leftmost = false;
        } else {
            if (p < hi) pdqsort_impl(arr, p + 1, hi, depth, false);
            if (p == lo) break;
            hi = p - 1;
        }
    }
    
    /* Insertion sort for small arrays */
    if (hi > lo) insertion_sort(arr + lo, hi - lo + 1);
}

void pdq_sort(int *arr, size_t n) {
    /* Simplified pdqsort - just use introsort for now */
    intro_sort(arr, n);
}

/* ============================================================
 * IPNSORT-INSPIRED — Simplified version of key ipnsort techniques
 * sqrt(N) pivot sampling + sorting networks + branchless partition
 * ============================================================ */

/* Integer square root */
static size_t isqrt_baseline(size_t n) {
    if (n < 2) return n;
    size_t x = n;
    size_t y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    return x;
}

/* sqrt(N) recursive pivot sampling */
static int sqrt_pivot_sample(int *arr, size_t lo, size_t hi) {
    size_t n = hi - lo + 1;
    if (n <= 16) {
        size_t mid = lo + n / 2;
        return arr[median3(arr, lo, mid, hi)];
    }
    
    size_t sample_size = isqrt_baseline(n);
    if (sample_size < 3) sample_size = 3;
    if (sample_size > 32) sample_size = 32;
    
    /* Sample evenly spaced elements */
    int samples[32];
    size_t step = n / sample_size;
    for (size_t i = 0; i < sample_size; i++) {
        size_t pos = lo + i * step;
        if (pos >= hi) pos = hi - 1;
        samples[i] = arr[pos];
    }
    
    /* Sort samples using insertion sort */
    for (size_t i = 1; i < sample_size; i++) {
        int key = samples[i];
        size_t j = i;
        while (j > 0 && samples[j-1] > key) {
            samples[j] = samples[j-1];
            j--;
        }
        samples[j] = key;
    }
    
    return samples[sample_size / 2];
}

/* Sorting network for small arrays (up to 16) */
#define SWAP_IF_GREATER(a, b) do { \
    int tmp = arr[a]; \
    int is_greater = (tmp > arr[b]); \
    arr[a] = is_greater ? arr[b] : tmp; \
    arr[b] = is_greater ? tmp : arr[b]; \
} while(0)

static void sort_network_16(int *arr, size_t n) {
    if (n <= 1) return;
    if (n == 2) {
        SWAP_IF_GREATER(0, 1);
        return;
    }
    if (n <= 4) {
        SWAP_IF_GREATER(0, 1); SWAP_IF_GREATER(2, 3);
        SWAP_IF_GREATER(0, 2); SWAP_IF_GREATER(1, 3);
        SWAP_IF_GREATER(1, 2);
        return;
    }
    if (n <= 8) {
        /* 8-element sorting network */
        SWAP_IF_GREATER(0, 1); SWAP_IF_GREATER(2, 3); SWAP_IF_GREATER(4, 5); SWAP_IF_GREATER(6, 7);
        SWAP_IF_GREATER(0, 2); SWAP_IF_GREATER(1, 3); SWAP_IF_GREATER(4, 6); SWAP_IF_GREATER(5, 7);
        SWAP_IF_GREATER(1, 2); SWAP_IF_GREATER(5, 6);
        SWAP_IF_GREATER(0, 4); SWAP_IF_GREATER(3, 7);
        SWAP_IF_GREATER(1, 5); SWAP_IF_GREATER(2, 6);
        SWAP_IF_GREATER(1, 4); SWAP_IF_GREATER(3, 6);
        SWAP_IF_GREATER(2, 4); SWAP_IF_GREATER(3, 5);
        SWAP_IF_GREATER(3, 4);
        return;
    }
    
    /* For n > 8, fall back to insertion sort */
    insertion_sort(arr, n);
}

/* Branchless cyclic partition (simplified version) */
static size_t partition_lomuto_branchless(int *arr, size_t lo, size_t hi, int pivot) {
    size_t write_idx = lo;
    
    for (size_t read_idx = lo; read_idx < hi; read_idx++) {
        int is_less = (arr[read_idx] < pivot);
        
        /* Branchless conditional swap */
        int temp = arr[write_idx];
        arr[write_idx] = is_less ? arr[read_idx] : arr[write_idx];
        arr[read_idx] = is_less ? temp : arr[read_idx];
        
        write_idx += is_less;
    }
    
    /* Place pivot at correct position */
    int temp = arr[write_idx];
    arr[write_idx] = arr[hi];
    arr[hi] = temp;
    
    return write_idx;
}

static void ipnsort_impl(int *arr, size_t lo, size_t hi, int depth) {
    while (hi - lo > 20) {
        if (depth == 0) {
            heap_sort(arr + lo, hi - lo + 1);
            return;
        }
        depth--;
        
        /* sqrt(N) pivot sampling */
        int pivot = sqrt_pivot_sample(arr, lo, hi);
        
        /* Find pivot position and move to end */
        size_t piv_pos = lo;
        for (size_t i = lo; i <= hi; i++) {
            if (arr[i] == pivot) {
                piv_pos = i;
                break;
            }
        }
        arr[piv_pos] = arr[hi];
        arr[hi] = pivot;
        
        /* Branchless Lomuto partition */
        size_t p = partition_lomuto_branchless(arr, lo, hi, pivot);
        
        /* Tail recursion optimization */
        if (p - lo < hi - p) {
            if (p > lo) ipnsort_impl(arr, lo, p - 1, depth);
            lo = p + 1;
        } else {
            if (p < hi) ipnsort_impl(arr, p + 1, hi, depth);
            hi = (p > 0) ? p - 1 : 0;
            if (p == 0) break;
        }
    }
    
    /* Sorting network for small arrays */
    if (hi > lo) sort_network_16(arr + lo, hi - lo + 1);
}

void ipn_sort(int *arr, size_t n) {
    if (n <= 1) return;
    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;
    ipnsort_impl(arr, 0, n - 1, depth);
}

/* ============================================================
 * VERIFICATION
 * ============================================================ */

#ifdef BASELINES_MAIN

static int int_cmp(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

#ifdef BASELINES_MAIN
int main(void) {
    const int n = 10000;
    int *test = malloc(n * sizeof(int));
    int *expected = malloc(n * sizeof(int));
    int *work = malloc(n * sizeof(int));

    srand(42);
    for (int i = 0; i < n; i++) test[i] = rand() % 20001 - 10000;
    memcpy(expected, test, n * sizeof(int));
    qsort(expected, n, sizeof(int), int_cmp);

    struct { const char *name; void (*fn)(int *, size_t); } algs[] = {
        {"insertion_sort", insertion_sort},
        {"heap_sort",      heap_sort},
        {"quick_sort",     quick_sort},
        {"merge_sort",     merge_sort},
        {"intro_sort",     intro_sort},
        {"radix_sort",     radix_sort},
        {"shell_sort",     shell_sort},
        {"pdq_sort",       pdq_sort},
        {"ipn_sort",       ipn_sort},
    };

    for (int i = 0; i < 9; i++) {
        memcpy(work, test, n * sizeof(int));
        algs[i].fn(work, n);
        bool ok = memcmp(work, expected, n * sizeof(int)) == 0;
        printf("%s %s\n", ok ? "✅" : "❌", algs[i].name);
    }

    free(test); free(expected); free(work);
    return 0;
}

#endif
#endif /* BASELINES_MAIN */
