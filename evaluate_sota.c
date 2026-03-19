/*
 * evaluate_sota.c — SOTA Sorting Algorithm Evaluation
 * Compares candidate against qsort, pdqsort, and ipnsort
 */

#include "evaluate.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

/* Import the candidate sort function */
extern void candidate_sort(int *arr, size_t n);

static void usage(const char *prog) {
    printf("Usage: %s [OPTIONS]\n", prog);
    printf("  --quick     Quick correctness check only\n");
    printf("  --json      Output results in JSON format\n");
    printf("  --verbose   Verbose output\n");
    printf("  --help      This help message\n");
}

int main(int argc, char *argv[]) {
    bool quick_mode = false;
    bool json_mode = false;
    bool verbose = false;

    /* Parse command line arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--quick") == 0) {
            quick_mode = true;
        } else if (strcmp(argv[i], "--json") == 0) {
            json_mode = true;
        } else if (strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            usage(argv[0]);
            return 1;
        }
    }

    if (!json_mode) {
        printf("============================================================\n");
        printf("SOTA SORTING ALGORITHM EVALUATION\n");
        printf("Candidate vs qsort vs pdqsort vs ipnsort\n");
        printf("============================================================\n");
    }

    return run_sota_evaluation(candidate_sort, quick_mode, json_mode, verbose);
}