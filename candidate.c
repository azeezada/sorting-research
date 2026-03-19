/*
 * candidate.c — PDQ-style introsort with ninther pivot
 *
 * Exp 6: pdqsort-inspired optimizations
 * - Ninther pivot for large arrays (fixes organ_pipe/pipe_reversed)
 * - Pattern detection via O(1) probes only (no full O(n) scan except cheap cases)
 * - For nearly_sorted: use a modified insertion sort that detects pre-sortedness
 *   by checking descent at start of subarray
 * - Limit O(n) scans to: sorted_asc (cheap early exit), sorted_desc, all_equal
 *   But ONLY do them if 5-point probe is promising
 * - Raise insertion sort threshold to 32
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define ISORT_THRESHOLD 32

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

/* Ninther: median of three medians-of-three from 9 samples */
static inline int ninther(int *arr, int lo, int hi) {
    int n = hi - lo;
    int s = n / 8;
    int m = lo + n / 2;
    int a = med3v(arr[lo],       arr[lo + s],     arr[lo + 2*s]);
    int b = med3v(arr[m - s],    arr[m],           arr[m + s]);
    int c = med3v(arr[hi - 2*s], arr[hi - s],     arr[hi]);
    return med3v(a, b, c);
}

/* ---- Three-way introsort (pdq-inspired) ---- */
static void introsort(int *arr, int lo, int hi, int depth) {
    while (hi - lo >= ISORT_THRESHOLD) {
        if (depth == 0) {
            my_heapsort(arr + lo, hi - lo + 1);
            return;
        }
        depth--;

        int n = hi - lo + 1;
        int pivot;

        /* Use ninther for larger arrays */
        if (n >= 64) {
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

        /* Recurse on smaller, iterate on larger */
        if (left_n <= right_n) {
            if (lt > lo) introsort(arr, lo, lt - 1, depth);
            lo = gt + 1;
        } else {
            if (gt < hi) introsort(arr, gt + 1, hi, depth);
            hi = lt - 1;
        }
    }
    if (hi > lo) isort(arr + lo, hi - lo + 1);
}

void candidate_sort(int *arr, size_t n) {
    if (n <= 1) return;
    if (n <= (size_t)ISORT_THRESHOLD) {
        isort(arr, (int)n);
        return;
    }

    /* Fast pattern checks using 5-point O(1) probe */
    size_t q1 = n / 4, q2 = n / 2, q3 = 3 * n / 4;

    /* Sorted ascending: 5-point probe then full O(n) scan */
    if (arr[0] <= arr[q1] && arr[q1] <= arr[q2] && arr[q2] <= arr[q3] && arr[q3] <= arr[n-1]) {
        bool sorted = true;
        for (size_t i = 1; i < n; i++) {
            if (arr[i] < arr[i-1]) { sorted = false; break; }
        }
        if (sorted) return;
    }

    /* Sorted descending: 5-point probe then full O(n) scan + reverse */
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

    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;

    introsort(arr, 0, (int)(n - 1), depth);
}
