/*
 * sota_baselines.c - State-of-the-art sorting algorithm baselines
 * Implements pdqsort and ipnsort for competitive benchmarking
 */

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

/* ============================================================
 * SHARED UTILITIES
 * ============================================================ */

static inline void swap_ints(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

static void insertion_sort_range(int *arr, size_t lo, size_t hi) {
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

static size_t median3_idx(int *arr, size_t a, size_t b, size_t c) {
    if (arr[a] < arr[b]) {
        if (arr[b] < arr[c]) return b;
        return (arr[a] < arr[c]) ? c : a;
    } else {
        if (arr[a] < arr[c]) return a;
        return (arr[b] < arr[c]) ? c : b;
    }
}

/* Integer square root */
static size_t isqrt(size_t n) {
    if (n < 2) return n;
    size_t x = n;
    size_t y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    return x;
}

/* ============================================================
 * HEAPSORT (for fallback)
 * ============================================================ */

static void sift_down(int *arr, size_t start, size_t end) {
    size_t root = start;
    while (2 * root + 1 <= end) {
        size_t child = 2 * root + 1;
        if (child + 1 <= end && arr[child] < arr[child + 1])
            child++;
        if (arr[root] < arr[child]) {
            swap_ints(&arr[root], &arr[child]);
            root = child;
        } else {
            return;
        }
    }
}

static void heapsort_range(int *arr, size_t lo, size_t hi) {
    size_t n = hi - lo + 1;
    int *a = arr + lo;
    
    /* Build max heap */
    for (size_t i = n / 2; i > 0; i--)
        sift_down(a, i - 1, n - 1);
    
    /* Extract elements */
    for (size_t end = n - 1; end > 0; end--) {
        swap_ints(&a[0], &a[end]);
        sift_down(a, 0, end - 1);
    }
}

/* ============================================================
 * PDQSORT IMPLEMENTATION
 * ============================================================ */

/* Branchless Lomuto partition */
static size_t partition_branchless(int *arr, size_t lo, size_t hi, int pivot) {
    size_t i = lo;
    for (size_t j = lo; j < hi; j++) {
        bool is_less = (arr[j] < pivot);
        /* Conditional swap using ternary operations */
        if (is_less) {
            swap_ints(&arr[i], &arr[j]);
            i++;
        }
    }
    /* Place pivot */
    arr[hi] = arr[i];
    arr[i] = pivot;
    return i;
}

/* Pattern detection for nearly sorted arrays */
static bool is_partial_insertion_sort_applicable(int *arr, size_t lo, size_t hi) {
    const size_t max_insertion_elements = 5;
    if (hi - lo + 1 <= max_insertion_elements) return false;
    
    size_t count = 0;
    for (size_t i = lo + 1; i <= hi && count <= max_insertion_elements; i++) {
        if (arr[i] < arr[i-1]) count++;
    }
    return count <= max_insertion_elements;
}

/* Three-way partition for equal elements */
static void partition_equal_elements(int *arr, size_t lo, size_t hi, int pivot, 
                                   size_t *eq_begin, size_t *eq_end) {
    size_t i = lo, j = lo, k = hi;
    
    while (j <= k) {
        if (arr[j] < pivot) {
            swap_ints(&arr[i], &arr[j]);
            i++; j++;
        } else if (arr[j] > pivot) {
            swap_ints(&arr[j], &arr[k]);
            k--;
        } else {
            j++;
        }
    }
    *eq_begin = i;
    *eq_end = j - 1;
}

static void pdqsort_impl(int *arr, size_t lo, size_t hi, int depth, bool leftmost) {
    while (hi > lo && hi - lo > 24) {
        if (depth == 0) {
            heapsort_range(arr, lo, hi);
            return;
        }
        depth--;

        /* Pattern detection for nearly sorted */
        if (leftmost && is_partial_insertion_sort_applicable(arr, lo, hi)) {
            insertion_sort_range(arr, lo, hi);
            return;
        }

        /* Median-of-3 pivot selection */
        size_t mid = lo + (hi - lo) / 2;
        size_t piv_idx = median3_idx(arr, lo, mid, hi);
        int pivot = arr[piv_idx];
        
        /* Move pivot to end */
        swap_ints(&arr[piv_idx], &arr[hi]);

        /* Check for many equal elements */
        size_t eq_begin, eq_end;
        partition_equal_elements(arr, lo, hi - 1, pivot, &eq_begin, &eq_end);
        
        if (eq_end >= eq_begin && (eq_end - eq_begin) > (hi - lo) / 4) {
            /* Many equal elements - put pivot back and handle equal partition */
            arr[hi] = arr[eq_end];
            arr[eq_end] = pivot;
            
            if (eq_begin > lo) pdqsort_impl(arr, lo, eq_begin - 1, depth, leftmost);
            if (eq_end < hi) pdqsort_impl(arr, eq_end + 1, hi, depth, false);
            return;
        }

        /* Regular branchless partition */
        size_t p = partition_branchless(arr, lo, hi, pivot);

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
            hi = (p > 0) ? p - 1 : 0;
            if (p == 0) break;
        }
    }
    
    /* Insertion sort for small arrays */
    if (hi > lo) insertion_sort_range(arr, lo, hi);
}

void pdqsort_baseline(int *arr, size_t n) {
    if (n <= 1) return;
    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;
    pdqsort_impl(arr, 0, n - 1, depth, true);
}

/* ============================================================
 * IPNSORT IMPLEMENTATION 
 * ============================================================ */

/* sqrt(N) recursive pivot sampling */
static int sqrt_pivot_sample(int *arr, size_t lo, size_t hi) {
    size_t n = hi - lo + 1;
    if (n <= 16) {
        size_t mid = lo + n / 2;
        return arr[median3_idx(arr, lo, mid, hi)];
    }
    
    size_t sample_size = isqrt(n);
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

/* Sorting network for small arrays (simplified) */
static void sort_network_small(int *arr, size_t n) {
    if (n <= 1) return;
    if (n == 2) {
        if (arr[0] > arr[1]) swap_ints(&arr[0], &arr[1]);
        return;
    }
    if (n <= 4) {
        if (arr[0] > arr[1]) swap_ints(&arr[0], &arr[1]);
        if (n >= 3 && arr[2] > arr[3]) swap_ints(&arr[2], &arr[3]);
        if (n >= 3 && arr[0] > arr[2]) swap_ints(&arr[0], &arr[2]);
        if (arr[1] > arr[3]) swap_ints(&arr[1], &arr[3]);
        if (arr[1] > arr[2]) swap_ints(&arr[1], &arr[2]);
        return;
    }
    /* For larger small arrays, use insertion sort */
    for (size_t i = 1; i < n; i++) {
        int key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j-1] > key) {
            arr[j] = arr[j-1];
            j--;
        }
        arr[j] = key;
    }
}

/* Branchless cyclic partition (simplified version) */
static size_t partition_lomuto_branchless(int *arr, size_t lo, size_t hi, int pivot) {
    size_t write_idx = lo;
    
    for (size_t read_idx = lo; read_idx < hi; read_idx++) {
        if (arr[read_idx] < pivot) {
            swap_ints(&arr[write_idx], &arr[read_idx]);
            write_idx++;
        }
    }
    
    /* Place pivot at correct position */
    swap_ints(&arr[write_idx], &arr[hi]);
    return write_idx;
}

static void ipnsort_impl(int *arr, size_t lo, size_t hi, int depth) {
    while (hi > lo && hi - lo > 20) {
        if (depth == 0) {
            heapsort_range(arr, lo, hi);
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
        swap_ints(&arr[piv_pos], &arr[hi]);
        
        /* Branchless Lomuto partition */
        size_t p = partition_lomuto_branchless(arr, lo, hi, pivot);
        
        /* Tail recursion optimization */
        if (p - lo < hi - p) {
            if (p > lo) ipnsort_impl(arr, lo, p - 1, depth);
            lo = p + 1;
        } else {
            if (p < hi) ipnsort_impl(arr, p + 1, hi, depth);
            if (p == 0) break;
            hi = (p > 0) ? p - 1 : 0;
        }
    }
    
    /* Sorting network for small arrays */
    if (hi > lo) sort_network_small(arr + lo, hi - lo + 1);
}

void ipnsort_baseline(int *arr, size_t n) {
    if (n <= 1) return;
    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;
    ipnsort_impl(arr, 0, n - 1, depth);
}