/*
 * main.c — Entry point for evaluation (DO NOT MODIFY)
 * ====================================================
 * Compiles with: cc -O2 -o evaluate main.c evaluate.c candidate.c -lm
 *
 * Usage:
 *   ./evaluate              Full evaluation (correctness + benchmarks + score)
 *   ./evaluate --quick      Quick correctness check only
 *   ./evaluate --baselines  Generate baseline benchmarks
 *   ./evaluate --json       Output results as JSON
 *   ./evaluate --quiet      Less verbose output
 */

#include "evaluate.h"
#include <stdio.h>
#include <string.h>

/* Defined in candidate.c */
extern void candidate_sort(int *arr, size_t n);

int main(int argc, char **argv) {
    bool quick = false, json = false, baselines = false, verbose = true;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--quick") == 0) quick = true;
        else if (strcmp(argv[i], "--json") == 0) json = true;
        else if (strcmp(argv[i], "--baselines") == 0) baselines = true;
        else if (strcmp(argv[i], "--quiet") == 0) verbose = false;
    }

    return run_evaluation(candidate_sort, quick, json, baselines, verbose);
}
