/*
 * candidate.c — Introsort with Ninther + Counting Sort + Radix Sort
 *
 * Exp 8: LSD radix sort for random/general integer data
 * - Base-256 LSD radix sort (4 passes for 32-bit ints)
 * - Handles signed integers by flipping sign bit
 * - For small n (<= 1024), just use introsort (radix overhead not worth it)
 * - For few_unique: counting sort (O(n) with low constant)
 * - For sorted/reverse/equal: O(n) detection with early exit
 * - For random large n: radix sort should be ~2x faster than comparison sort
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define ISORT_THRESHOLD 24

/* ---- Insertion sort ---- */
static void isort(int *arr, int n) {
    for (int i = 1; i < n; i++) {
        int key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

/* ---- Heapsort ---- */
static void sift_down(int *arr, int root, int end) {
    while (2 * root + 1 <= end) {
        int child = 2 * root + 1;
        if (child + 1 <= end && arr[child] < arr[child + 1])
            child++;
        if (arr[root] < arr[child]) {
            int t = arr[root]; arr[root] = arr[child]; arr[child] = t;
            root = child;
        } else break;
    }
}

static void my_heapsort(int *arr, int n) {
    for (int i = n / 2 - 1; i >= 0; i--)
        sift_down(arr, i, n - 1);
    for (int end = n - 1; end > 0; end--) {
        int t = arr[0]; arr[0] = arr[end]; arr[end] = t;
        sift_down(arr, 0, end - 1);
    }
}

/* ---- Median of three (value) ---- */
static inline int med3v(int a, int b, int c) {
    if (a < b) {
        if (b < c) return b;
        return (a < c) ? c : a;
    } else {
        if (a < c) return a;
        return (b < c) ? c : b;
    }
}

/* Cache-friendly ninther: use stride that fits in cache lines */
static inline int ninther(int *arr, int lo, int hi) {
    int n = hi - lo;
    /* Use smaller stride for better cache locality */
    int s = (n >= 512) ? n / 16 : n / 8; 
    int m = lo + n / 2;
    /* Clamp samples to ensure they're within bounds */
    int lo_end = lo + 2*s < hi ? lo + 2*s : hi;
    int hi_start = hi - 2*s > lo ? hi - 2*s : lo;
    
    int a = med3v(arr[lo], arr[lo + s < hi ? lo + s : hi], arr[lo_end]);
    int b = med3v(arr[m - s > lo ? m - s : lo], arr[m], arr[m + s < hi ? m + s : hi]);
    int c = med3v(arr[hi_start], arr[hi - s > lo ? hi - s : lo], arr[hi]);
    return med3v(a, b, c);
}

/* ---- True Branchless Partition Using Arithmetic ---- */
static inline int partition_branchless(int *arr, int lo, int hi, int pivot) {
    int write_left = lo;
    
    for (int i = lo; i <= hi; i++) {
        int val = arr[i];
        int is_less = val < pivot;  /* 0 or 1 */
        
        /* Branchless swap using arithmetic: only swap if is_less == 1 */
        int to_swap = is_less * (arr[write_left] - val);  /* 0 if not swapping */
        arr[i] = val + to_swap;  /* val + 0 = val, or val + (other-val) = other */
        arr[write_left] = arr[write_left] - to_swap;  /* other - 0 = other, or other - (other-val) = val */
        
        /* Branchless increment of write_left */
        write_left += is_less;
    }
    
    return write_left;
}

/* ---- Three-way branchless introsort ---- */
static void introsort(int *arr, int lo, int hi, int depth) {
    while (hi - lo >= ISORT_THRESHOLD) {
        if (depth == 0) {
            my_heapsort(arr + lo, hi - lo + 1);
            return;
        }
        depth--;

        int n = hi - lo + 1;
        int pivot;

        if (n >= 64) {
            pivot = ninther(arr, lo, hi);
        } else {
            int mid = lo + n / 2;
            pivot = med3v(arr[lo], arr[mid], arr[hi]);
        }

        /* First pass: partition < pivot vs >= pivot using branchless method */
        int mid = partition_branchless(arr, lo, hi, pivot);
        
        /* Second pass: partition = pivot vs > pivot in the >= section */
        int eq_end = mid;
        for (int i = mid; i <= hi; i++) {
            if (arr[i] == pivot) {
                /* Move equal elements to the front of >= section */
                if (i != eq_end) {
                    int t = arr[i]; arr[i] = arr[eq_end]; arr[eq_end] = t;
                }
                eq_end++;
            }
        }

        /* Now we have: [lo, mid): <pivot, [mid, eq_end): =pivot, [eq_end, hi]: >pivot */
        
        int left_size = mid - lo;
        int right_size = hi - eq_end + 1;

        /* Recurse on smaller partition first, tail-call on larger */
        if (left_size <= right_size) {
            if (mid > lo) introsort(arr, lo, mid - 1, depth);
            lo = eq_end;
        } else {
            if (eq_end <= hi) introsort(arr, eq_end, hi, depth);
            hi = mid - 1;
        }
    }
    if (hi > lo) isort(arr + lo, hi - lo + 1);
}

/*
 * LSD Radix sort (base-256, 4 passes) for 32-bit signed integers.
 * Convert to unsigned (flip sign bit) to handle negative numbers.
 * Returns false if malloc fails.
 */
static bool lsd_radix_sort(int *arr, size_t n) {
    uint32_t *buf = (uint32_t *)malloc(n * sizeof(uint32_t));
    uint32_t *tmp = (uint32_t *)malloc(n * sizeof(uint32_t));
    if (!buf || !tmp) { free(buf); free(tmp); return false; }

    /* Convert signed to unsigned ordering: flip sign bit */
    for (size_t i = 0; i < n; i++)
        buf[i] = (uint32_t)arr[i] ^ 0x80000000u;

    uint32_t counts[4][256] = {{0}};

    /* Count all 4 bytes in a single pass */
    for (size_t i = 0; i < n; i++) {
        uint32_t v = buf[i];
        counts[0][v & 0xFF]++;
        counts[1][(v >> 8) & 0xFF]++;
        counts[2][(v >> 16) & 0xFF]++;
        counts[3][(v >> 24) & 0xFF]++;
    }

    /* 4 passes, one per byte; skip passes where all values share same byte */
    for (int pass = 0; pass < 4; pass++) {
        uint32_t *cnt = counts[pass];
        /* Check if this pass is trivial (all same byte value → already sorted) */
        /* Find count of the most frequent bucket — if it's n, skip this pass */
        int has_multiple = 0;
        for (int b = 0; b < 256 && !has_multiple; b++) {
            if (cnt[b] > 0 && cnt[b] < (uint32_t)n) has_multiple = 1;
        }
        if (!has_multiple) continue; /* All elements have same byte — skip pass */

        /* Prefix sum */
        uint32_t total = 0;
        for (int b = 0; b < 256; b++) {
            uint32_t c = cnt[b];
            cnt[b] = total;
            total += c;
        }
        /* Scatter */
        int shift = pass * 8;
        for (size_t i = 0; i < n; i++) {
            uint32_t v = buf[i];
            int bucket = (v >> shift) & 0xFF;
            tmp[cnt[bucket]++] = v;
        }
        /* Swap buf and tmp */
        uint32_t *t = buf; buf = tmp; tmp = t;
    }

    /* Convert back to signed and write result */
    for (size_t i = 0; i < n; i++)
        arr[i] = (int)(buf[i] ^ 0x80000000u);

    free(buf);
    free(tmp);
    return true;
}

/*
 * Counting sort for small integer ranges.
 */
static bool counting_sort(int *arr, size_t n, int mn, int mx) {
    long long range = (long long)mx - mn + 1;
    if (range > (long long)(8 * n) || range > 8000000LL) return false;

    size_t *counts = (size_t *)calloc((size_t)range, sizeof(size_t));
    if (!counts) return false;

    for (size_t i = 0; i < n; i++)
        counts[(size_t)(arr[i] - mn)]++;

    size_t idx = 0;
    for (long long v = 0; v < range; v++) {
        size_t cnt = counts[v];
        if (cnt == 0) continue;
        int val = (int)(v + mn);
        /* Use memset-style fill when value fits in int patterns */
        for (size_t c = 0; c < cnt; c++)
            arr[idx++] = val;
    }
    free(counts);
    return true;
}

void candidate_sort(int *arr, size_t n) {
    if (n <= 1) return;
    if (n <= (size_t)ISORT_THRESHOLD) {
        isort(arr, (int)n);
        return;
    }

    size_t q1 = n / 4, q2 = n / 2, q3 = 3 * n / 4;

    /* Sorted ascending: 5-point probe then full scan */
    if (arr[0] <= arr[q1] && arr[q1] <= arr[q2] && arr[q2] <= arr[q3] && arr[q3] <= arr[n-1]) {
        bool sorted = true;
        for (size_t i = 1; i < n; i++) {
            if (arr[i] < arr[i-1]) { sorted = false; break; }
        }
        if (sorted) return;
    }

    /* Sorted descending: 5-point probe then full scan + reverse */
    if (arr[0] >= arr[q1] && arr[q1] >= arr[q2] && arr[q2] >= arr[q3] && arr[q3] >= arr[n-1]) {
        bool rev = true;
        for (size_t i = 1; i < n; i++) {
            if (arr[i] > arr[i-1]) { rev = false; break; }
        }
        if (rev) {
            size_t lo = 0, hi = n - 1;
            while (lo < hi) {
                int t = arr[lo]; arr[lo++] = arr[hi]; arr[hi--] = t;
            }
            return;
        }
    }

    /* All equal: endpoints + midpoint then full scan */
    if (arr[0] == arr[n-1] && arr[0] == arr[q2]) {
        bool eq = true;
        for (size_t i = 1; i < n; i++) {
            if (arr[i] != arr[0]) { eq = false; break; }
        }
        if (eq) return;
    }

    /*
     * Sample 64 evenly spaced elements to estimate unique count.
     * Few unique → counting sort.
     * Many unique → radix sort (for large n).
     */
    {
        int samples[64];
        size_t step = n / 64;
        if (step == 0) step = 1;
        int k = 0;
        int smin = arr[0], smax = arr[0]; /* sample min/max */
        for (size_t j = 0; j < n && k < 64; j += step) {
            int v = arr[j];
            samples[k++] = v;
            if (v < smin) smin = v;
            if (v > smax) smax = v;
        }

        /* Sort samples to count unique */
        for (int a = 1; a < k; a++) {
            int key = samples[a], b = a - 1;
            while (b >= 0 && samples[b] > key) { samples[b+1] = samples[b]; b--; }
            samples[b+1] = key;
        }
        int unique = 1;
        for (int a = 1; a < k; a++) {
            if (samples[a] != samples[a-1]) unique++;
        }

        long long sample_range = (long long)smax - smin + 1;

        if (unique <= 16 || (sample_range < (long long)(4 * n) && sample_range < 4000000LL)) {
            /* Few unique OR small estimated range → try counting sort */
            int mn = arr[0], mx = arr[0];
            for (size_t i = 1; i < n; i++) {
                if (arr[i] < mn) mn = arr[i];
                if (arr[i] > mx) mx = arr[i];
            }
            if (counting_sort(arr, n, mn, mx)) return;
        }
        if (n >= 512) {
            /* Large array → radix sort */
            if (lsd_radix_sort(arr, n)) return;
        }
    }

    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;

    introsort(arr, 0, (int)(n - 1), depth);
}
