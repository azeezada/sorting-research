/*
 * evaluate.c — Sorting Algorithm Evaluation Harness (DO NOT MODIFY)
 * =================================================================
 * Provides input generators, correctness verification, benchmarking,
 * and composite scoring.
 */

#include "evaluate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

/* ============================================================
 * CONSTANTS
 * ============================================================ */

const char *DIST_NAMES[DIST_COUNT] = {
    "random", "nearly_sorted", "few_unique", "sorted_asc", "sorted_desc",
    "organ_pipe", "random_tail", "sawtooth", "all_equal", "pipe_reversed",
    "zipfian", "bimodal", "adversarial", "large_n",
    "full_range_64bit", "float_bits", "sparse_huge_range", "random_64bit_ints",
    "anti_radix"
};

/* Research-backed weights: Bentley-McIlroy, TimSort, pdqsort papers */
const double DIST_WEIGHTS[DIST_COUNT] = {
    0.14,  /* random */
    0.11,  /* nearly_sorted */
    0.07,  /* few_unique */
    0.04,  /* sorted_asc */
    0.04,  /* sorted_desc */
    0.03,  /* organ_pipe */
    0.03,  /* random_tail */
    0.03,  /* sawtooth */
    0.02,  /* all_equal */
    0.03,  /* pipe_reversed */
    0.06,  /* zipfian */
    0.05,  /* bimodal */
    0.03,  /* adversarial */
    0.03,  /* large_n */
    0.08,  /* full_range_64bit */
    0.08,  /* float_bits */
    0.08,  /* sparse_huge_range */
    0.06,  /* random_64bit_ints */
    0.10,  /* anti_radix - highest weight for hardest test */
};

const size_t BENCH_SIZES[NUM_SIZES] = { 100, 1000, 10000, 100000 };

/* ============================================================
 * PRNG — xoshiro256** for deterministic, fast random
 * ============================================================ */

typedef struct { uint64_t s[4]; } rng_t;

static inline uint64_t rotl(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

static uint64_t rng_next(rng_t *rng) {
    uint64_t *s = rng->s;
    uint64_t result = rotl(s[1] * 5, 7) * 9;
    uint64_t t = s[1] << 17;
    s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);
    return result;
}

static rng_t rng_seed(uint64_t seed) {
    rng_t rng;
    /* SplitMix64 to initialize from single seed */
    for (int i = 0; i < 4; i++) {
        seed += 0x9E3779B97F4A7C15ULL;
        uint64_t z = seed;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        rng.s[i] = z ^ (z >> 31);
    }
    return rng;
}

static int rng_int_range(rng_t *rng, int lo, int hi) {
    if (lo >= hi) return lo;
    uint64_t range = (uint64_t)(hi - lo + 1);
    return lo + (int)(rng_next(rng) % range);
}

/* ============================================================
 * INPUT GENERATORS
 * ============================================================ */

void gen_random(int *arr, size_t n, uint64_t seed) {
    rng_t rng = rng_seed(seed);
    int range = (int)n * 10;
    for (size_t i = 0; i < n; i++)
        arr[i] = rng_int_range(&rng, -range, range);
}

void gen_nearly_sorted(int *arr, size_t n, uint64_t seed) {
    for (size_t i = 0; i < n; i++) arr[i] = (int)i;
    if (n <= 1) return;
    rng_t rng = rng_seed(seed);
    size_t swaps = n / 100;
    if (swaps < 1) swaps = 1;
    for (size_t s = 0; s < swaps; s++) {
        size_t i = rng_next(&rng) % n;
        size_t j = rng_next(&rng) % n;
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
    }
}

void gen_few_unique(int *arr, size_t n, uint64_t seed) {
    rng_t rng = rng_seed(seed);
    for (size_t i = 0; i < n; i++)
        arr[i] = rng_int_range(&rng, 0, 9);
}

void gen_sorted_asc(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    for (size_t i = 0; i < n; i++) arr[i] = (int)i;
}

void gen_sorted_desc(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    for (size_t i = 0; i < n; i++) arr[i] = (int)(n - i);
}

void gen_organ_pipe(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    size_t half = n / 2;
    for (size_t i = 0; i < half; i++) arr[i] = (int)i;
    for (size_t i = 0; i < n - half; i++) arr[half + i] = (int)(half - i);
}

void gen_random_tail(int *arr, size_t n, uint64_t seed) {
    size_t sorted_part = (size_t)(n * 0.9);
    for (size_t i = 0; i < sorted_part; i++) arr[i] = (int)i;
    rng_t rng = rng_seed(seed);
    for (size_t i = sorted_part; i < n; i++)
        arr[i] = rng_int_range(&rng, 0, (int)n);
}

void gen_sawtooth(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    size_t tooth = (size_t)sqrt((double)n);
    if (tooth < 2) tooth = 2;
    for (size_t i = 0; i < n; i++)
        arr[i] = (int)(i % tooth);
}

void gen_all_equal(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    for (size_t i = 0; i < n; i++) arr[i] = 42;
}

void gen_pipe_reversed(int *arr, size_t n, uint64_t seed) {
    (void)seed;
    size_t half = n / 2;
    for (size_t i = 0; i < half; i++) arr[i] = (int)(half - i);
    for (size_t i = 0; i < n - half; i++) arr[half + i] = (int)i;
}

void gen_zipfian(int *arr, size_t n, uint64_t seed) {
    /* Zipfian distribution (s=1.0) - 80/20 rule in real data */
    rng_t rng = rng_seed(seed);
    size_t unique_values = n / 10; /* 10% unique values */
    if (unique_values < 2) unique_values = 2;
    
    /* Generate values with Zipfian frequency */
    double total_weight = 0.0;
    for (size_t i = 1; i <= unique_values; i++) {
        total_weight += 1.0 / i; /* Harmonic series for s=1 */
    }
    
    for (size_t i = 0; i < n; i++) {
        double r = (double)(rng_next(&rng) % 10000) / 10000.0;
        double cumulative = 0.0;
        for (size_t rank = 1; rank <= unique_values; rank++) {
            cumulative += (1.0 / rank) / total_weight;
            if (r <= cumulative) {
                arr[i] = (int)rank;
                break;
            }
        }
    }
}

void gen_bimodal(int *arr, size_t n, uint64_t seed) {
    /* Bimodal distribution - two peaks */
    rng_t rng = rng_seed(seed);
    for (size_t i = 0; i < n; i++) {
        if (rng_next(&rng) % 2 == 0) {
            /* First mode: values around 10 */
            arr[i] = rng_int_range(&rng, 5, 15);
        } else {
            /* Second mode: values around 1000 */
            arr[i] = rng_int_range(&rng, 995, 1005);
        }
    }
}

void gen_adversarial(int *arr, size_t n, uint64_t seed) {
    /* Median-of-3 killer pattern */
    (void)seed;
    for (size_t i = 0; i < n; i++) arr[i] = (int)i;
    size_t k = n / 2;
    for (size_t i = 0; i + k < n; i += 2) {
        int tmp = arr[i]; arr[i] = arr[i + k]; arr[i + k] = tmp;
    }
}

void gen_large_n(int *arr, size_t n, uint64_t seed) {
    /* Large N test - same as random but ensure we test scalability */
    gen_random(arr, n, seed);
}

void gen_full_range_64bit(int *arr, size_t n, uint64_t seed) {
    /* Full 64-bit range integers truncated to 32-bit - 
     * This breaks counting sort due to huge range (2^32 values)
     * and breaks radix sort efficiency with sparse high-order bits */
    rng_t rng = rng_seed(seed);
    for (size_t i = 0; i < n; i++) {
        /* Generate 64-bit value and truncate to signed 32-bit */
        uint64_t val64 = rng_next(&rng);
        arr[i] = (int)(val64 & 0xFFFFFFFF);
        /* Sign extend if necessary */
        if (arr[i] & 0x80000000) {
            arr[i] = (int)((uint32_t)arr[i]); /* Proper signed conversion */
        }
    }
}

void gen_float_bits(int *arr, size_t n, uint64_t seed) {
    /* Float bit patterns cast as integers - creates weird distributions
     * that break pattern detection and radix sort assumptions */
    rng_t rng = rng_seed(seed);
    for (size_t i = 0; i < n; i++) {
        /* Generate random float and reinterpret as int */
        union { float f; int i; } convert;
        convert.f = (float)rng_next(&rng) / (float)UINT64_MAX;
        convert.f *= 1000000.0f; /* Scale to reasonable range */
        arr[i] = convert.i;
    }
}

void gen_sparse_huge_range(int *arr, size_t n, uint64_t seed) {
    /* Sparse values across huge range - range >> n, making counting sort O(range) */
    rng_t rng = rng_seed(seed);
    const int HUGE_RANGE = 1000000000; /* 1 billion range for 100K elements */
    for (size_t i = 0; i < n; i++) {
        /* Generate sparse values with big gaps */
        int base = rng_int_range(&rng, 0, HUGE_RANGE - 1000);
        arr[i] = base + (int)(rng_next(&rng) % 100); /* Small clusters in huge range */
    }
}

void gen_random_64bit_ints(int *arr, size_t n, uint64_t seed) {
    /* True 64-bit random integers mapped to 32-bit space via hash
     * Creates high-entropy data that defeats most optimizations */
    rng_t rng = rng_seed(seed);
    for (size_t i = 0; i < n; i++) {
        uint64_t val = rng_next(&rng);
        /* Hash down to 32-bit to preserve entropy across full int range */
        val ^= val >> 32;
        val ^= val >> 16; 
        val ^= val >> 8;
        arr[i] = (int)(val & 0x7FFFFFFF); /* Keep positive for easier handling */
        if (rng_next(&rng) & 1) arr[i] = -arr[i]; /* Random signs */
    }
}

void gen_anti_radix(int *arr, size_t n, uint64_t seed) {
    /* Anti-radix distribution: Specifically designed to break LSD radix sort
     * - Each byte position has maximum entropy (all 256 values present)
     * - No early termination possible on any pass
     * - Forces all 4 passes for 32-bit ints
     * - Defeats counting sort (too many unique values)
     * This should force fallback to comparison-based sorting */
    rng_t rng = rng_seed(seed);
    
    /* Generate numbers where each byte position is maximally random */
    for (size_t i = 0; i < n; i++) {
        /* Construct integer with random byte in each position */
        uint32_t val = 0;
        val |= (rng_next(&rng) & 0xFF);         /* Byte 0: random */
        val |= (rng_next(&rng) & 0xFF) << 8;   /* Byte 1: random */
        val |= (rng_next(&rng) & 0xFF) << 16;  /* Byte 2: random */
        val |= (rng_next(&rng) & 0xFF) << 24;  /* Byte 3: random */
        
        arr[i] = (int)val;
        
        /* Mix in some negative values to break sign-bit optimizations */
        if (rng_next(&rng) & 1) {
            arr[i] = -arr[i];
        }
    }
    
    /* Ensure we have exactly 256 different values in each byte position
     * by overriding a few elements to guarantee maximum entropy */
    if (n >= 1024) {
        for (int byte_pos = 0; byte_pos < 4; byte_pos++) {
            for (int byte_val = 0; byte_val < 256; byte_val++) {
                size_t idx = (byte_pos * 256 + byte_val) % n;
                uint32_t old_val = (uint32_t)abs(arr[idx]);
                /* Clear the target byte and set it to byte_val */
                uint32_t mask = ~(0xFFU << (byte_pos * 8));
                uint32_t new_val = (old_val & mask) | (byte_val << (byte_pos * 8));
                arr[idx] = (int)new_val;
            }
        }
    }
}

void gen_distribution(distribution_t dist, int *arr, size_t n, uint64_t seed) {
    switch (dist) {
        case DIST_RANDOM:         gen_random(arr, n, seed); break;
        case DIST_NEARLY_SORTED:  gen_nearly_sorted(arr, n, seed); break;
        case DIST_FEW_UNIQUE:     gen_few_unique(arr, n, seed); break;
        case DIST_SORTED_ASC:     gen_sorted_asc(arr, n, seed); break;
        case DIST_SORTED_DESC:    gen_sorted_desc(arr, n, seed); break;
        case DIST_ORGAN_PIPE:     gen_organ_pipe(arr, n, seed); break;
        case DIST_RANDOM_TAIL:    gen_random_tail(arr, n, seed); break;
        case DIST_SAWTOOTH:       gen_sawtooth(arr, n, seed); break;
        case DIST_ALL_EQUAL:      gen_all_equal(arr, n, seed); break;
        case DIST_PIPE_REVERSED:  gen_pipe_reversed(arr, n, seed); break;
        case DIST_ZIPFIAN:        gen_zipfian(arr, n, seed); break;
        case DIST_BIMODAL:        gen_bimodal(arr, n, seed); break;
        case DIST_ADVERSARIAL:    gen_adversarial(arr, n, seed); break;
        case DIST_LARGE_N:        gen_large_n(arr, n, seed); break;
        case DIST_FULL_RANGE_64BIT: gen_full_range_64bit(arr, n, seed); break;
        case DIST_FLOAT_BITS:     gen_float_bits(arr, n, seed); break;
        case DIST_SPARSE_HUGE_RANGE: gen_sparse_huge_range(arr, n, seed); break;
        case DIST_RANDOM_64BIT_INTS: gen_random_64bit_ints(arr, n, seed); break;
        case DIST_ANTI_RADIX:     gen_anti_radix(arr, n, seed); break;
        default: break;
    }
}

/* Adversarial generators */
void gen_median_of_three_killer(int *arr, size_t n) {
    for (size_t i = 0; i < n; i++) arr[i] = (int)i;
    size_t k = n / 2;
    for (size_t i = 0; i + k < n; i += 2) {
        int tmp = arr[i]; arr[i] = arr[i + k]; arr[i + k] = tmp;
    }
}

void gen_mcilroy_killer(int *arr, size_t n) {
    int lo = 0, hi = (int)n - 1;
    for (size_t i = 0; i < n; i++) {
        if (i % 2 == 0) arr[i] = lo++;
        else arr[i] = hi--;
    }
}

void gen_rotated_sorted(int *arr, size_t n) {
    size_t k = n / 3;
    for (size_t i = 0; i < n - k; i++) arr[i] = (int)(i + k);
    for (size_t i = 0; i < k; i++) arr[n - k + i] = (int)i;
}

/* ============================================================
 * CORRECTNESS VERIFICATION
 * ============================================================ */

static int int_cmp(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static bool check_sorted(const int *arr, size_t n) {
    for (size_t i = 1; i < n; i++)
        if (arr[i] < arr[i - 1]) return false;
    return true;
}

static bool check_permutation(const int *orig, const int *sorted, size_t n) {
    /* Sort copies of both and compare */
    int *a = malloc(n * sizeof(int));
    int *b = malloc(n * sizeof(int));
    if (!a || !b) { free(a); free(b); return false; }
    memcpy(a, orig, n * sizeof(int));
    memcpy(b, sorted, n * sizeof(int));
    qsort(a, n, sizeof(int), int_cmp);
    qsort(b, n, sizeof(int), int_cmp);
    bool eq = memcmp(a, b, n * sizeof(int)) == 0;
    free(a); free(b);
    return eq;
}

static bool run_check(correctness_result_t *res, sort_fn_t fn,
                      const char *name, const int *input, size_t n) {
    int *arr = malloc(n * sizeof(int));
    int *expected = malloc(n * sizeof(int));
    if (n > 0 && (!arr || !expected)) {
        if (res->failure_count < 20)
            snprintf(res->failures[res->failure_count++], 256, "ALLOC FAIL on %s", name);
        free(arr); free(expected);
        return false;
    }

    if (n > 0) {
        memcpy(arr, input, n * sizeof(int));
        memcpy(expected, input, n * sizeof(int));
    }
    qsort(expected, n, sizeof(int), int_cmp);

    fn(arr, n);

    if (!check_sorted(arr, n)) {
        if (res->failure_count < 20)
            snprintf(res->failures[res->failure_count++], 256, "NOT SORTED: %s (n=%zu)", name, n);
        free(arr); free(expected);
        return false;
    }
    if (memcmp(arr, expected, n * sizeof(int)) != 0) {
        if (!check_permutation(input, arr, n)) {
            if (res->failure_count < 20)
                snprintf(res->failures[res->failure_count++], 256, "NOT PERMUTATION: %s (n=%zu)", name, n);
        } else {
            if (res->failure_count < 20)
                snprintf(res->failures[res->failure_count++], 256, "WRONG ORDER: %s (n=%zu)", name, n);
        }
        free(arr); free(expected);
        return false;
    }

    free(arr); free(expected);
    return true;
}

correctness_result_t verify_correctness(sort_fn_t sort_fn) {
    correctness_result_t res = { .passed = true, .failure_count = 0 };

    /* Edge cases */
    { int a[] = {}; run_check(&res, sort_fn, "empty", a, 0); }
    { int a[] = {7}; run_check(&res, sort_fn, "single", a, 1); }
    { int a[] = {1,2}; run_check(&res, sort_fn, "two_sorted", a, 2); }
    { int a[] = {2,1}; run_check(&res, sort_fn, "two_rev", a, 2); }
    { int a[] = {5,5}; run_check(&res, sort_fn, "two_equal", a, 2); }
    { int a[] = {3,2,1}; run_check(&res, sort_fn, "three_rev", a, 3); }
    { int a[] = {0,0,0,0,0}; run_check(&res, sort_fn, "all_zeros", a, 5); }
    { int a[] = {-5,-3,-8,-1,-10}; run_check(&res, sort_fn, "negatives", a, 5); }
    { int a[] = {-3,0,5,-1,2,-4,3}; run_check(&res, sort_fn, "mixed_signs", a, 7); }
    { int a[] = {1000000000,-1000000000,0,1000000,-1000000}; run_check(&res, sort_fn, "large_vals", a, 5); }
    { int a[] = {1,1,1,2,2,3,1,2,1}; run_check(&res, sort_fn, "dup_heavy", a, 9); }

    /* Distribution patterns at various sizes */
    size_t test_sizes[] = { 10, 100, 1000, 5000, 10000 };
    int num_test_sizes = 5;

    for (int si = 0; si < num_test_sizes && res.failure_count < 15; si++) {
        size_t sz = test_sizes[si];
        int *arr = malloc(sz * sizeof(int));
        if (!arr) continue;

        for (int d = 0; d < DIST_COUNT && res.failure_count < 15; d++) {
            gen_distribution((distribution_t)d, arr, sz, 42);
            char name[64];
            snprintf(name, 64, "%s_%zu", DIST_NAMES[d], sz);
            run_check(&res, sort_fn, name, arr, sz);
        }

        /* Adversarial */
        gen_median_of_three_killer(arr, sz);
        { char name[64]; snprintf(name, 64, "mot_killer_%zu", sz);
          run_check(&res, sort_fn, name, arr, sz); }

        gen_mcilroy_killer(arr, sz);
        { char name[64]; snprintf(name, 64, "mcilroy_%zu", sz);
          run_check(&res, sort_fn, name, arr, sz); }

        gen_rotated_sorted(arr, sz);
        { char name[64]; snprintf(name, 64, "rotated_%zu", sz);
          run_check(&res, sort_fn, name, arr, sz); }

        free(arr);
    }

    /* Differential fuzz testing */
    printf("  Running %d fuzz iterations...\n", FUZZ_ITERATIONS);
    rng_t rng = rng_seed(12345);
    for (int i = 0; i < FUZZ_ITERATIONS && res.failure_count < 15; i++) {
        size_t n = rng_next(&rng) % 201;  /* 0..200 */
        int *arr = malloc(n * sizeof(int));
        if (!arr) continue;

        int pattern = rng_next(&rng) % 8;
        switch (pattern) {
            case 0: gen_random(arr, n, rng_next(&rng)); break;
            case 1: gen_sorted_asc(arr, n, 0); break;
            case 2: gen_sorted_desc(arr, n, 0); break;
            case 3: gen_organ_pipe(arr, n, 0); break;
            case 4: gen_all_equal(arr, n, 0); break;
            case 5: gen_few_unique(arr, n, rng_next(&rng)); break;
            case 6: gen_nearly_sorted(arr, n, rng_next(&rng)); break;
            case 7: gen_sawtooth(arr, n, 0); break;
        }

        char name[64];
        snprintf(name, 64, "fuzz_%d_%zu", pattern, n);
        run_check(&res, sort_fn, name, arr, n);
        free(arr);
    }

    res.passed = (res.failure_count == 0);
    return res;
}

/* ============================================================
 * BENCHMARKING
 * ============================================================ */

#ifdef __APPLE__
#include <mach/mach_time.h>
static double get_time_us(void) {
    static mach_timebase_info_data_t info = {0};
    if (info.denom == 0) mach_timebase_info(&info);
    return (double)mach_absolute_time() * info.numer / info.denom / 1000.0;
}
#else
static double get_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e6 + ts.tv_nsec / 1000.0;
}
#endif

static int dbl_cmp(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

bench_result_t run_benchmarks(sort_fn_t sort_fn, bool verbose) {
    bench_result_t res;
    memset(&res, 0, sizeof(res));

    for (int d = 0; d < DIST_COUNT; d++) {
        for (int si = 0; si < NUM_SIZES; si++) {
            size_t n = BENCH_SIZES[si];
            int *source = malloc(n * sizeof(int));
            int *arr = malloc(n * sizeof(int));
            if (!source || !arr) { free(source); free(arr); continue; }

            gen_distribution((distribution_t)d, source, n, 42);

            double times[BENCH_REPEATS];
            for (int r = 0; r < BENCH_REPEATS; r++) {
                memcpy(arr, source, n * sizeof(int));
                double t0 = get_time_us();
                sort_fn(arr, n);
                double t1 = get_time_us();
                times[r] = t1 - t0;
            }

            qsort(times, BENCH_REPEATS, sizeof(double), dbl_cmp);
            res.points[d][si].time_us = times[BENCH_REPEATS / 2];  /* median */
            res.points[d][si].peak_bytes = n * sizeof(int);

            if (verbose)
                printf("  %-16s n=%7zu  %10.1f us\n",
                       DIST_NAMES[d], n, res.points[d][si].time_us);

            free(source);
            free(arr);
        }
    }
    return res;
}

/* ============================================================
 * COMPOSITE SCORING
 * ============================================================ */

score_result_t compute_composite(bench_result_t *candidate, bench_result_t *baseline, bool verbose) {
    score_result_t res = {0};
    int score_idx = NUM_SIZES - 1;  /* Use largest size */

    if (verbose) {
        printf("\n%-18s %6s %12s %12s %8s\n", "Distribution", "Weight",
               "Candidate", "Baseline", "Ratio");
        printf("------------------------------------------------------------\n");
    }

    for (int d = 0; d < DIST_COUNT; d++) {
        double ct = candidate->points[d][score_idx].time_us;
        double bt = baseline->points[d][score_idx].time_us;
        double ratio = (bt > 0.001) ? ct / bt : 1.0;
        res.ratios[d] = ratio;
        res.weighted_sum += DIST_WEIGHTS[d] * ratio;

        if (ratio > 3.0) res.penalties += 0.10;

        if (verbose) {
            const char *mark = (ratio < 0.95) ? " <<" : (ratio > 1.5) ? " !!" : "";
            printf("%-18s %6.2f %10.1f us %10.1f us %7.4f%s\n",
                   DIST_NAMES[d], DIST_WEIGHTS[d], ct, bt, ratio, mark);
        }
    }

    res.composite = res.weighted_sum + res.penalties;

    if (verbose) {
        printf("------------------------------------------------------------\n");
        printf("%-18s %.6f\n", "Weighted score:", res.weighted_sum);
        if (res.penalties > 0)
            printf("%-18s +%.2f\n", "Penalties:", res.penalties);
        printf("%-18s %.6f\n", "COMPOSITE:", res.composite);
    }

    return res;
}

/* ============================================================
 * MULTI-BASELINE COMPOSITE SCORING
 * ============================================================ */

multi_score_result_t compute_multi_baseline_composite(bench_result_t *candidate, 
                                                    bench_result_t baselines[NUM_BASELINES], 
                                                    bool verbose) {
    multi_score_result_t res;
    memset(&res, 0, sizeof(res));
    int score_idx = NUM_SIZES - 1;  /* Use largest size */

    if (verbose) {
        printf("\n%-18s %6s", "Distribution", "Weight");
        for (int b = 0; b < NUM_BASELINES; b++) {
            printf(" %12s", BASELINE_NAMES[b]);
        }
        printf("\n");
        printf("----");
        for (int i = 0; i < 18; i++) printf("-");
        printf(" ------");
        for (int b = 0; b < NUM_BASELINES; b++) {
            printf(" ------------");
        }
        printf("\n");
    }

    for (int d = 0; d < DIST_COUNT; d++) {
        double ct = candidate->points[d][score_idx].time_us;
        
        if (verbose) {
            printf("%-18s %6.2f", DIST_NAMES[d], DIST_WEIGHTS[d]);
        }
        
        for (int b = 0; b < NUM_BASELINES; b++) {
            double bt = baselines[b].points[d][score_idx].time_us;
            double ratio = (bt > 0.001) ? ct / bt : 1.0;
            res.ratios[b][d] = ratio;
            res.weighted_sum[b] += DIST_WEIGHTS[d] * ratio;

            if (ratio > 3.0) res.penalties[b] += 0.10;

            if (verbose) {
                const char *mark = (ratio < 0.95) ? " <<" : (ratio > 1.5) ? " !!" : "";
                printf(" %10.4f%s", ratio, mark);
            }
        }
        
        if (verbose) printf("\n");
    }

    for (int b = 0; b < NUM_BASELINES; b++) {
        res.composite[b] = res.weighted_sum[b] + res.penalties[b];
    }

    if (verbose) {
        printf("----");
        for (int i = 0; i < 18; i++) printf("-");
        printf(" ------");
        for (int b = 0; b < NUM_BASELINES; b++) {
            printf(" ------------");
        }
        printf("\n");
        printf("%-18s %6s", "Weighted score:", "");
        for (int b = 0; b < NUM_BASELINES; b++) {
            printf(" %10.6f", res.weighted_sum[b]);
        }
        printf("\n");
        
        bool has_penalties = false;
        for (int b = 0; b < NUM_BASELINES; b++) {
            if (res.penalties[b] > 0) has_penalties = true;
        }
        if (has_penalties) {
            printf("%-18s %6s", "Penalties:", "");
            for (int b = 0; b < NUM_BASELINES; b++) {
                printf(" %10.2f", res.penalties[b]);
            }
            printf("\n");
        }
        
        printf("%-18s %6s", "COMPOSITE:", "");
        for (int b = 0; b < NUM_BASELINES; b++) {
            printf(" %10.6f", res.composite[b]);
        }
        printf("\n");
    }

    return res;
}

/* ============================================================
 * BASELINES — Multiple baseline algorithms for comparison
 * ============================================================ */

void baseline_sort(int *arr, size_t n) {
    qsort(arr, n, sizeof(int), int_cmp);
}

/* Forward declarations for SOTA baselines */
void pdq_sort(int *arr, size_t n);
void ipn_sort(int *arr, size_t n);
#define pdqsort_baseline pdq_sort
#define ipnsort_baseline ipn_sort

/* Baseline array for multi-baseline evaluation */
const char *BASELINE_NAMES[NUM_BASELINES] = {
    "qsort", "pdqsort", "ipnsort"
};

sort_fn_t BASELINE_FUNCTIONS[NUM_BASELINES] = {
    baseline_sort, pdqsort_baseline, ipnsort_baseline
};

/* ============================================================
 * FULL EVALUATION PIPELINE
 * ============================================================ */

int run_evaluation(sort_fn_t candidate_sort, bool quick_mode, bool json_mode,
                   bool baseline_mode, bool verbose) {
    if (baseline_mode) {
        printf("============================================================\n");
        printf("BASELINE BENCHMARKS — stdlib qsort()\n");
        printf("============================================================\n");
        bench_result_t base = run_benchmarks(baseline_sort, true);

        /* Save baseline to file */
        FILE *f = fopen("baseline_results.bin", "wb");
        if (f) { fwrite(&base, sizeof(base), 1, f); fclose(f); }
        printf("\nBaseline saved to baseline_results.bin\n");
        return 0;
    }

    /* Phase 1: Correctness */
    printf("\n============================================================\n");
    printf("PHASE 1: CORRECTNESS VERIFICATION\n");
    printf("============================================================\n");
    correctness_result_t cr = verify_correctness(candidate_sort);

    if (!cr.passed) {
        printf("FAILED — %d failures:\n", cr.failure_count);
        for (int i = 0; i < cr.failure_count; i++)
            printf("  %s\n", cr.failures[i]);
        if (json_mode)
            printf("{\"correct\":false,\"composite\":null,\"status\":\"crash\"}\n");
        return 1;
    }
    printf("  PASSED all correctness checks\n");

    if (quick_mode) {
        printf("\nQuick correctness check passed.\n");
        if (json_mode) printf("{\"correct\":true,\"status\":\"quick_pass\"}\n");
        return 0;
    }

    /* Phase 2: Benchmarks */
    printf("\n============================================================\n");
    printf("PHASE 2: PERFORMANCE BENCHMARKS\n");
    printf("============================================================\n");
    bench_result_t cand = run_benchmarks(candidate_sort, verbose);

    /* Phase 3: Composite score */
    printf("\n============================================================\n");
    printf("PHASE 3: COMPOSITE SCORE\n");
    printf("============================================================\n");

    /* Load baseline */
    bench_result_t base;
    FILE *f = fopen("baseline_results.bin", "rb");
    if (!f) {
        printf("No baseline found, generating...\n");
        base = run_benchmarks(baseline_sort, false);
        f = fopen("baseline_results.bin", "wb");
        if (f) { fwrite(&base, sizeof(base), 1, f); fclose(f); }
    } else {
        fread(&base, sizeof(base), 1, f);
        fclose(f);
    }

    score_result_t score = compute_composite(&cand, &base, verbose);

    /* Summary */
    printf("\n============================================================\n");
    printf("SUMMARY\n");
    printf("============================================================\n");
    printf("correct:        true\n");
    printf("composite:      %.6f\n", score.composite);
    printf("penalties:      %.2f\n", score.penalties);
    printf("status:         %s\n", score.composite < 1.0 ? "keep" : "discard");

    if (json_mode) {
        printf("\n{\"correct\":true,\"composite\":%.6f,\"penalties\":%.2f,\"status\":\"%s\"",
               score.composite, score.penalties,
               score.composite < 1.0 ? "keep" : "discard");
        printf(",\"ratios\":{");
        for (int d = 0; d < DIST_COUNT; d++) {
            if (d > 0) printf(",");
            printf("\"%s\":%.6f", DIST_NAMES[d], score.ratios[d]);
        }
        printf("}}\n");
    }

    return score.composite < 1.0 ? 0 : 1;
}

/* ============================================================
 * SOTA EVALUATION PIPELINE
 * ============================================================ */

int run_sota_evaluation(sort_fn_t candidate_sort, bool quick_mode, bool json_mode, bool verbose) {
    /* Phase 1: Correctness */
    printf("\n============================================================\n");
    printf("PHASE 1: CORRECTNESS VERIFICATION\n");
    printf("============================================================\n");
    correctness_result_t cr = verify_correctness(candidate_sort);

    if (!cr.passed) {
        printf("FAILED — %d failures:\n", cr.failure_count);
        for (int i = 0; i < cr.failure_count; i++)
            printf("  %s\n", cr.failures[i]);
        if (json_mode)
            printf("{\"correct\":false,\"composite\":null,\"status\":\"crash\"}\n");
        return 1;
    }
    printf("  PASSED all correctness checks\n");

    if (quick_mode) {
        printf("\nQuick correctness check passed.\n");
        if (json_mode) printf("{\"correct\":true,\"status\":\"quick_pass\"}\n");
        return 0;
    }

    /* Phase 2: Benchmarks */
    printf("\n============================================================\n");
    printf("PHASE 2: PERFORMANCE BENCHMARKS\n");
    printf("============================================================\n");
    bench_result_t cand = run_benchmarks(candidate_sort, verbose);

    /* Phase 3: Generate/load SOTA baselines */
    printf("\n============================================================\n");
    printf("PHASE 3: SOTA BASELINE BENCHMARKS\n");
    printf("============================================================\n");
    
    bench_result_t baselines[NUM_BASELINES];
    for (int b = 0; b < NUM_BASELINES; b++) {
        char filename[64];
        snprintf(filename, sizeof(filename), "%s_baseline.bin", BASELINE_NAMES[b]);
        
        FILE *f = fopen(filename, "rb");
        if (!f) {
            printf("Generating %s baseline...\n", BASELINE_NAMES[b]);
            baselines[b] = run_benchmarks(BASELINE_FUNCTIONS[b], false);
            f = fopen(filename, "wb");
            if (f) { 
                fwrite(&baselines[b], sizeof(baselines[b]), 1, f); 
                fclose(f); 
            }
        } else {
            fread(&baselines[b], sizeof(baselines[b]), 1, f);
            fclose(f);
            printf("Loaded %s baseline from cache\n", BASELINE_NAMES[b]);
        }
    }

    /* Phase 4: Multi-baseline composite score */
    printf("\n============================================================\n");
    printf("PHASE 4: MULTI-BASELINE COMPOSITE SCORES\n");
    printf("============================================================\n");

    multi_score_result_t score = compute_multi_baseline_composite(&cand, baselines, verbose);

    /* Summary */
    printf("\n============================================================\n");
    printf("SUMMARY - SOTA COMPARISON\n");
    printf("============================================================\n");
    printf("correct:        true\n");
    for (int b = 0; b < NUM_BASELINES; b++) {
        printf("vs %-10s  composite: %.6f  penalties: %.2f\n", 
               BASELINE_NAMES[b], score.composite[b], score.penalties[b]);
    }

    /* Find best baseline performance */
    double best_composite = score.composite[0];
    int best_baseline = 0;
    for (int b = 1; b < NUM_BASELINES; b++) {
        if (score.composite[b] < best_composite) {
            best_composite = score.composite[b];
            best_baseline = b;
        }
    }
    
    printf("\nBest performance: %.6f vs %s (%.1fx vs qsort)\n", 
           best_composite, BASELINE_NAMES[best_baseline],
           1.0 / best_composite);

    if (json_mode) {
        printf("\n{\"correct\":true,\"sota_results\":{");
        for (int b = 0; b < NUM_BASELINES; b++) {
            if (b > 0) printf(",");
            printf("\"%s\":{\"composite\":%.6f,\"penalties\":%.2f}", 
                   BASELINE_NAMES[b], score.composite[b], score.penalties[b]);
        }
        printf("},\"best_vs\":\"%s\",\"best_composite\":%.6f}\n", 
               BASELINE_NAMES[best_baseline], best_composite);
    }

    /* Return 0 if we beat at least one SOTA baseline */
    for (int b = 1; b < NUM_BASELINES; b++) {  /* Skip qsort (index 0) */
        if (score.composite[b] < 1.0) return 0;
    }
    return 1;
}
