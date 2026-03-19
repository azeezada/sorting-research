/*
 * candidate.c — Introsort with Three-Way Partitioning
 * - Three-way (DNF) partitioning: O(n) for all_equal, few_unique
 * - Heapsort fallback at depth limit: O(n log n) guaranteed
 * - Insertion sort for n <= 16
 * - Pattern detection: sorted_asc, sorted_desc, all_equal
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define ISORT_THRESHOLD 16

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
static inline int med3(int a, int b, int c) {
    if (a < b) {
        if (b < c) return b;
        return (a < c) ? c : a;
    } else {
        if (a < c) return a;
        return (b < c) ? c : b;
    }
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
        int mid = lo + n / 2;
        int pivot = med3(arr[lo], arr[mid], arr[hi]);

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
        /* arr[lo..lt-1] < pivot, arr[lt..gt] == pivot, arr[gt+1..hi] > pivot */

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

    /* Pattern detection — O(n) single pass checks */
    /* Check sorted ascending */
    bool asc = true, desc = true, equal = true;
    for (size_t i = 1; i < n && (asc || desc || equal); i++) {
        if (arr[i] < arr[i-1]) asc = false;
        if (arr[i] > arr[i-1]) desc = false;
        if (arr[i] != arr[i-1]) equal = false;
    }
    if (asc || equal) return;  /* already sorted or all equal */
    if (desc) {
        /* Reverse in place */
        size_t lo = 0, hi = n - 1;
        while (lo < hi) {
            int t = arr[lo]; arr[lo++] = arr[hi]; arr[hi--] = t;
        }
        return;
    }

    int depth = 0;
    for (size_t nn = n; nn > 1; nn >>= 1) depth++;
    depth *= 2;

    introsort(arr, 0, (int)(n - 1), depth);
}
