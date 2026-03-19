/*
 * evaluate.h — Sorting Algorithm Evaluation Harness (DO NOT MODIFY)
 * =================================================================
 * Provides input generators, correctness verification, benchmarking,
 * and composite scoring for sorting algorithms.
 *
 * The candidate includes this header and links against evaluate.c.
 */

#ifndef EVALUATE_H
#define EVALUATE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* ============================================================
 * SORT FUNCTION SIGNATURE
 * ============================================================
 * The candidate must implement this function.
 * - arr: array to sort IN PLACE
 * - n: number of elements
 */
typedef void (*sort_fn_t)(int *arr, size_t n);

/* ============================================================
 * INPUT DISTRIBUTIONS
 * ============================================================ */

typedef enum {
    DIST_RANDOM = 0,
    DIST_NEARLY_SORTED,
    DIST_FEW_UNIQUE,
    DIST_SORTED_ASC,
    DIST_SORTED_DESC,
    DIST_ORGAN_PIPE,
    DIST_RANDOM_TAIL,
    DIST_SAWTOOTH,
    DIST_ALL_EQUAL,
    DIST_PIPE_REVERSED,
    DIST_COUNT
} distribution_t;

/* Distribution names and weights */
extern const char *DIST_NAMES[DIST_COUNT];
extern const double DIST_WEIGHTS[DIST_COUNT];

/* Benchmark sizes */
#define NUM_SIZES 4
extern const size_t BENCH_SIZES[NUM_SIZES];

/* Number of repeat runs for median timing */
#define BENCH_REPEATS 7

/* Fuzz iterations for correctness */
#define FUZZ_ITERATIONS 10000

/* ============================================================
 * INPUT GENERATORS
 * ============================================================
 * All generators fill pre-allocated arrays deterministically (seeded).
 */
void gen_random(int *arr, size_t n, uint64_t seed);
void gen_nearly_sorted(int *arr, size_t n, uint64_t seed);
void gen_few_unique(int *arr, size_t n, uint64_t seed);
void gen_sorted_asc(int *arr, size_t n, uint64_t seed);
void gen_sorted_desc(int *arr, size_t n, uint64_t seed);
void gen_organ_pipe(int *arr, size_t n, uint64_t seed);
void gen_random_tail(int *arr, size_t n, uint64_t seed);
void gen_sawtooth(int *arr, size_t n, uint64_t seed);
void gen_all_equal(int *arr, size_t n, uint64_t seed);
void gen_pipe_reversed(int *arr, size_t n, uint64_t seed);

/* Generate array for a given distribution */
void gen_distribution(distribution_t dist, int *arr, size_t n, uint64_t seed);

/* Adversarial generators */
void gen_median_of_three_killer(int *arr, size_t n);
void gen_mcilroy_killer(int *arr, size_t n);
void gen_rotated_sorted(int *arr, size_t n);

/* ============================================================
 * CORRECTNESS VERIFICATION
 * ============================================================ */

typedef struct {
    bool passed;
    int failure_count;
    char failures[20][256];  /* up to 20 failure messages */
} correctness_result_t;

correctness_result_t verify_correctness(sort_fn_t sort_fn);

/* ============================================================
 * BENCHMARKING
 * ============================================================ */

typedef struct {
    double time_us;      /* median time in microseconds */
    size_t peak_bytes;   /* peak memory (estimated from array size) */
} bench_point_t;

typedef struct {
    bench_point_t points[DIST_COUNT][NUM_SIZES];
} bench_result_t;

bench_result_t run_benchmarks(sort_fn_t sort_fn, bool verbose);

/* ============================================================
 * COMPOSITE SCORING
 * ============================================================ */

typedef struct {
    double composite;
    double weighted_sum;
    double penalties;
    double ratios[DIST_COUNT];  /* candidate/baseline ratio per dist */
} score_result_t;

score_result_t compute_composite(bench_result_t *candidate, bench_result_t *baseline, bool verbose);

/* ============================================================
 * BASELINE
 * ============================================================
 * qsort-based baseline (stdlib). Used as comparison target.
 */
void baseline_sort(int *arr, size_t n);

/* Run full evaluation pipeline */
int run_evaluation(sort_fn_t candidate_sort, bool quick_mode, bool json_mode, bool baseline_mode, bool verbose);

#endif /* EVALUATE_H */
