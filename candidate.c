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

/* ---- Branchless Heapsort ---- */
static void sift_down_branchless(int *arr, int root, int end) {
    while (2 * root + 1 <= end) {
        int left_child = 2 * root + 1;
        int right_child = left_child + 1;
        
        /* Branchless selection of larger child */
        int has_right = right_child <= end;
        int right_larger = has_right && (arr[right_child] > arr[left_child]);
        int largest_child = left_child + right_larger;
        
        /* Branchless swap if needed */
        int needs_swap = arr[root] < arr[largest_child];
        int tmp = arr[root];
        arr[root] = needs_swap ? arr[largest_child] : arr[root];
        arr[largest_child] = needs_swap ? tmp : arr[largest_child];
        
        /* Branchless loop continuation */
        root = needs_swap ? largest_child : end + 1; /* Break if no swap */
    }
}

static void my_heapsort(int *arr, int n) {
    /* Build heap */
    for (int i = n / 2 - 1; i >= 0; i--)
        sift_down_branchless(arr, i, n - 1);
    
    /* Extract elements */
    for (int end = n - 1; end > 0; end--) {
        int t = arr[0]; arr[0] = arr[end]; arr[end] = t;
        sift_down_branchless(arr, 0, end - 1);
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

/* Integer square root using binary search */
static inline int isqrt(int n) {
    if (n < 2) return n;
    int x = n;
    int y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    return x;
}

/* sqrt(N) recursive sampling for better pivot selection */
static inline int sqrt_pivot_selection(int *arr, int lo, int hi) {
    int n = hi - lo + 1;
    
    /* For small arrays, use median-of-three */
    if (n <= 32) {
        int mid = lo + n / 2;
        return med3v(arr[lo], arr[mid], arr[hi]);
    }
    
    /* Sample sqrt(n) elements evenly spaced */
    int sample_size = isqrt(n);
    if (sample_size < 3) sample_size = 3;
    if (sample_size > 64) sample_size = 64; /* Cap to avoid overhead */
    
    int samples[64];
    int step = n / sample_size;
    if (step == 0) step = 1;
    
    for (int i = 0; i < sample_size; i++) {
        int pos = lo + (i * step);
        if (pos > hi) pos = hi;
        samples[i] = arr[pos];
    }
    
    /* Sort samples to find median */
    for (int i = 1; i < sample_size; i++) {
        int key = samples[i];
        int j = i - 1;
        while (j >= 0 && samples[j] > key) {
            samples[j + 1] = samples[j];
            j--;
        }
        samples[j + 1] = key;
    }
    
    return samples[sample_size / 2];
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

/* Sorting networks removed - using insertion sort for small arrays for correctness */

static void network_sort(int *arr, int n) {
    /* Use insertion sort for all small arrays to avoid sorting network bugs */
    if (n <= 1) return;
    isort(arr, n);
}

/* ---- Three-way introsort ---- */
static void introsort(int *arr, int lo, int hi, int depth) {
    while (hi - lo >= ISORT_THRESHOLD) {
        if (depth == 0) {
            my_heapsort(arr + lo, hi - lo + 1);
            return;
        }
        depth--;

        int n = hi - lo + 1;
        int pivot;

        if (n >= 128) {
            pivot = sqrt_pivot_selection(arr, lo, hi);
        } else if (n >= 64) {
            pivot = ninther(arr, lo, hi);
        } else {
            int mid = lo + n / 2;
            pivot = med3v(arr[lo], arr[mid], arr[hi]);
        }

        /* Dutch National Flag three-way partition */
        int lt = lo, gt = hi, i = lo;
        while (i <= gt) {
            if (arr[i] < pivot) {
                int t = arr[lt]; arr[lt++] = arr[i]; arr[i++] = t;
            } else if (arr[i] > pivot) {
                int t = arr[gt]; arr[gt--] = arr[i]; arr[i] = t;
            } else {
                i++;
            }
        }

        int left_n  = lt - lo;
        int right_n = hi - gt;

        if (left_n <= right_n) {
            if (lt > lo) introsort(arr, lo, lt - 1, depth);
            lo = gt + 1;
        } else {
            if (gt < hi) introsort(arr, gt + 1, hi, depth);
            hi = lt - 1;
        }
    }
    if (hi > lo) network_sort(arr + lo, hi - lo + 1);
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

    /* All equal: ultra-fast detection with minimal scanning */
    if (arr[0] == arr[n-1] && arr[0] == arr[q2]) {
        /* Extremely optimistic check: assume equal and verify with sparse sampling */
        int ref = arr[0];
        bool likely_equal = (arr[q1] == ref && arr[q3] == ref);
        
        if (likely_equal) {
            /* Check every 256th element for speed */
            size_t check_step = (n > 256) ? 256 : 1;
            bool eq = true;
            for (size_t i = 0; i < n && eq; i += check_step) {
                if (arr[i] != ref) { eq = false; }
            }
            if (eq) {
                /* If sparse check passes, do minimal verification */
                for (size_t i = 1; i < n; i++) {
                    if (arr[i] != ref) { eq = false; break; }
                }
                if (eq) return;
            }
        }
    }

    /*
     * Light sampling to estimate distribution characteristics.
     * Use fewer samples for speed, but make decision more accurate.
     */
    bool potentially_adversarial = false;
    bool weird_float_pattern = false;
    {
        int samples[32];  /* Reduced from 64 for speed */
        size_t sample_size = (n > 32) ? 32 : n;
        size_t step = n / sample_size;
        if (step == 0) step = 1;
        int k = 0;
        int smin = arr[0], smax = arr[0];
        for (size_t j = 0; j < n && k < (int)sample_size; j += step) {
            int v = arr[j];
            samples[k++] = v;
            if (v < smin) smin = v;
            if (v > smax) smax = v;
        }

        /* Optimized insertion sort for small sample */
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
        
        /* Check for adversarial patterns that might hurt quicksort variants */
        if (k >= 16) {
            /* Check if sample looks like median-of-3 killer (specific pattern) */
            int ascending = 0, descending = 0;
            for (int i = 1; i < k; i++) {
                if (samples[i] > samples[i-1]) ascending++;
                else if (samples[i] < samples[i-1]) descending++;
            }
            /* If sample is mostly sorted but not quite, might be adversarial */
            if ((ascending > k*0.7 && descending < k*0.2) || 
                (descending > k*0.7 && ascending < k*0.2)) {
                potentially_adversarial = true;
            }
        }
        
        /* Float pattern detection disabled - too aggressive */
        (void)weird_float_pattern;

        /* More aggressive counting sort thresholds */
        if (unique <= 20 || (sample_range < (long long)(6 * n) && sample_range < 6000000LL)) {
            /* Few unique OR reasonable range → try counting sort */
            int mn = arr[0], mx = arr[0];
            for (size_t i = 1; i < n; i++) {
                if (arr[i] < mn) mn = arr[i];
                if (arr[i] > mx) mx = arr[i];
            }
            if (counting_sort(arr, n, mn, mx)) return;
        }
        if (n >= 200) {
            /* Medium+ array → radix sort */
            if (lsd_radix_sort(arr, n)) return;
        }
    }

    /* Fallback: Choose algorithm based on size and pattern detection */
    if (potentially_adversarial || n >= 10000) {
        /* Use guaranteed O(n log n) heapsort for problematic patterns or large arrays */
        my_heapsort(arr, (int)n);
    } else {
        int depth = 0;
        for (size_t nn = n; nn > 1; nn >>= 1) depth++;
        depth *= 2;
        introsort(arr, 0, (int)(n - 1), depth);
    }
}
