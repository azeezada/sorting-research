/*
 * candidate.c — THE FILE THE AGENT MODIFIES
 * ==========================================
 * This is the ONLY file the research agent edits.
 *
 * Requirements:
 * - Implement candidate_sort(int *arr, size_t n) — sort arr in place
 * - Can use stdlib.h, string.h, math.h (standard headers only)
 * - Must handle: empty arrays, single elements, negatives, duplicates
 * - Must be deterministic (no random unless seeded consistently)
 *
 * The baseline is stdlib qsort(). Your job is to beat it.
 */

#include <stdlib.h>
#include <string.h>

/* ============================================================
 * CANDIDATE SORT IMPLEMENTATION
 * ============================================================
 * Baseline: just wraps qsort. The agent will replace this.
 */

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

void candidate_sort(int *arr, size_t n) {
    qsort(arr, n, sizeof(int), cmp_int);
}
