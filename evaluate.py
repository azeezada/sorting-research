#!/usr/bin/env python3
"""
Sorting Algorithm Evaluation Harness — DO NOT MODIFY
=====================================================
This is the ground truth for the auto-research system.
It verifies correctness and benchmarks performance.

Usage:
    python evaluate.py                    # Evaluate candidate.py
    python evaluate.py --baselines        # Run baseline benchmarks
    python evaluate.py --quick            # Quick correctness check only
"""

import importlib.util
import json
import os
import random
import sys
import time
import tracemalloc
from collections import Counter
from pathlib import Path

# ============================================================
# CONSTANTS — Fixed evaluation parameters
# ============================================================

BENCHMARK_SIZES = [100, 1_000, 10_000, 100_000]
BENCHMARK_REPEATS = 5  # median of N runs
CORRECTNESS_FUZZ_ITERATIONS = 5_000
HYPOTHESIS_MAX_EXAMPLES = 500

# Distribution weights for composite score
# Research-backed: Bentley-McIlroy, TimSort, pdqsort papers
DISTRIBUTION_WEIGHTS = {
    "random":         0.25,
    "nearly_sorted":  0.20,
    "few_unique":     0.12,
    "sorted_asc":     0.08,
    "sorted_desc":    0.08,
    "organ_pipe":     0.07,
    "random_tail":    0.07,
    "sawtooth":       0.05,
    "all_equal":      0.03,
    "pipe_reversed":  0.05,
}

assert abs(sum(DISTRIBUTION_WEIGHTS.values()) - 1.0) < 1e-9, "Weights must sum to 1.0"

# ============================================================
# INPUT GENERATORS — Deterministic (seeded) test data
# ============================================================

def gen_random(n, seed=42):
    """Uniform random integers."""
    rng = random.Random(seed)
    return [rng.randint(-n * 10, n * 10) for _ in range(n)]

def gen_nearly_sorted(n, seed=42):
    """Sorted with ~1% elements displaced."""
    if n <= 1:
        return list(range(n))
    rng = random.Random(seed)
    arr = list(range(n))
    swaps = max(1, n // 100)
    for _ in range(swaps):
        i, j = rng.randint(0, n - 1), rng.randint(0, n - 1)
        arr[i], arr[j] = arr[j], arr[i]
    return arr

def gen_few_unique(n, seed=42):
    """Only 10 distinct values."""
    rng = random.Random(seed)
    return [rng.randint(0, 9) for _ in range(n)]

def gen_sorted_asc(n, seed=42):
    """Already sorted ascending."""
    return list(range(n))

def gen_sorted_desc(n, seed=42):
    """Sorted descending."""
    return list(range(n, 0, -1))

def gen_organ_pipe(n, seed=42):
    """Mountain pattern: 0,1,2,...,peak,...,2,1,0"""
    half = n // 2
    return list(range(half)) + list(range(half, 0, -1))

def gen_random_tail(n, seed=42):
    """90% sorted, 10% random appended."""
    rng = random.Random(seed)
    sorted_part = list(range(int(n * 0.9)))
    random_part = [rng.randint(0, n) for _ in range(n - len(sorted_part))]
    return sorted_part + random_part

def gen_sawtooth(n, seed=42):
    """Repeating ascending runs of length ~sqrt(n)."""
    tooth_len = max(2, int(n ** 0.5))
    arr = []
    for i in range(n):
        arr.append(i % tooth_len)
    return arr

def gen_all_equal(n, seed=42):
    """All elements identical."""
    return [42] * n

def gen_pipe_reversed(n, seed=42):
    """Valley pattern: peak,...,2,1,0,1,2,...,peak"""
    half = n // 2
    return list(range(half, 0, -1)) + list(range(half))

GENERATORS = {
    "random":         gen_random,
    "nearly_sorted":  gen_nearly_sorted,
    "few_unique":     gen_few_unique,
    "sorted_asc":     gen_sorted_asc,
    "sorted_desc":    gen_sorted_desc,
    "organ_pipe":     gen_organ_pipe,
    "random_tail":    gen_random_tail,
    "sawtooth":       gen_sawtooth,
    "all_equal":      gen_all_equal,
    "pipe_reversed":  gen_pipe_reversed,
}

# ============================================================
# ADVERSARIAL INPUT GENERATORS
# ============================================================

def gen_median_of_three_killer(n):
    """Generates input that defeats median-of-three quicksort."""
    if n < 3:
        return list(range(n))
    arr = list(range(n))
    k = n // 2
    for i in range(0, n - k, 2):
        if i + k < n:
            arr[i], arr[i + k] = arr[i + k], arr[i]
    return arr

def gen_mcilroy_killer(n):
    """Simplified McIlroy-style adversarial input."""
    # Alternating high-low pattern that creates bad partitions
    arr = []
    lo, hi = 0, n - 1
    for i in range(n):
        if i % 2 == 0:
            arr.append(lo)
            lo += 1
        else:
            arr.append(hi)
            hi -= 1
    return arr

def gen_rotated_sorted(n, seed=42):
    """Sorted array rotated by ~1/3."""
    k = n // 3
    return list(range(k, n)) + list(range(k))

def gen_push_front(n, seed=42):
    """Sorted but first element is the maximum."""
    if n == 0:
        return []
    arr = list(range(1, n)) + [0]
    return [n - 1] + list(range(n - 1))

# ============================================================
# CORRECTNESS VERIFICATION
# ============================================================

def verify_correctness(sort_fn, verbose=True):
    """
    Comprehensive correctness verification.
    Returns (passed: bool, failures: list[str])
    """
    failures = []

    def check(name, input_arr):
        """Run one correctness check."""
        arr = input_arr[:]
        expected = sorted(input_arr)
        try:
            result = sort_fn(arr)
            # Handle in-place sorts that return None
            if result is None:
                result = arr
        except Exception as e:
            failures.append(f"CRASH on {name}: {e}")
            return False

        # Property 1: Output is sorted
        for i in range(len(result) - 1):
            if result[i] > result[i + 1]:
                failures.append(f"NOT SORTED on {name}: index {i}: {result[i]} > {result[i+1]}")
                return False

        # Property 2: Output is permutation of input
        if Counter(result) != Counter(input_arr):
            failures.append(f"NOT PERMUTATION on {name}: elements changed")
            return False

        # Property 3: Matches oracle
        if result != expected:
            failures.append(f"ORACLE MISMATCH on {name}")
            return False

        return True

    if verbose:
        print("Running correctness checks...")

    # Edge cases
    check("empty", [])
    check("single", [7])
    check("two_sorted", [1, 2])
    check("two_reversed", [2, 1])
    check("two_equal", [5, 5])
    check("three_sorted", [1, 2, 3])
    check("three_reversed", [3, 2, 1])
    check("all_zeros", [0, 0, 0, 0, 0])
    check("negatives", [-5, -3, -8, -1, -10])
    check("mixed_signs", [-3, 0, 5, -1, 2, -4, 3])
    check("large_values", [10**9, -10**9, 0, 10**6, -10**6])
    check("duplicates_heavy", [1, 1, 1, 2, 2, 3, 1, 2, 1])

    # Adversarial patterns
    for size in [10, 100, 1000]:
        check(f"sorted_asc_{size}", list(range(size)))
        check(f"sorted_desc_{size}", list(range(size, 0, -1)))
        check(f"all_equal_{size}", [42] * size)
        check(f"organ_pipe_{size}", gen_organ_pipe(size))
        check(f"pipe_reversed_{size}", gen_pipe_reversed(size))
        check(f"sawtooth_{size}", gen_sawtooth(size))
        check(f"nearly_sorted_{size}", gen_nearly_sorted(size))
        check(f"few_unique_{size}", gen_few_unique(size))
        check(f"random_tail_{size}", gen_random_tail(size))
        check(f"rotated_{size}", gen_rotated_sorted(size))
        check(f"push_front_{size}", gen_push_front(size))
        check(f"mot_killer_{size}", gen_median_of_three_killer(size))
        check(f"mcilroy_killer_{size}", gen_mcilroy_killer(size))

    # Differential fuzzing
    if verbose:
        print(f"Running {CORRECTNESS_FUZZ_ITERATIONS} fuzz iterations...")
    rng = random.Random(12345)
    patterns = ["random", "sorted", "reversed", "organ_pipe", "all_equal",
                "few_unique", "nearly_sorted", "sawtooth"]
    for i in range(CORRECTNESS_FUZZ_ITERATIONS):
        n = rng.randint(0, 200)
        pattern = rng.choice(patterns)

        if pattern == "random":
            arr = [rng.randint(-1000, 1000) for _ in range(n)]
        elif pattern == "sorted":
            arr = list(range(n))
        elif pattern == "reversed":
            arr = list(range(n, 0, -1))
        elif pattern == "organ_pipe":
            arr = gen_organ_pipe(n)
        elif pattern == "all_equal":
            arr = [rng.randint(-10, 10)] * n
        elif pattern == "few_unique":
            arr = [rng.randint(0, 3) for _ in range(n)]
        elif pattern == "nearly_sorted":
            arr = gen_nearly_sorted(n, seed=i)
        elif pattern == "sawtooth":
            arr = gen_sawtooth(n)

        if not check(f"fuzz_{pattern}_{i}", arr):
            # Stop early on fuzz failure — report the minimal case
            break

    # Property: Idempotence
    for size in [0, 1, 10, 100, 1000]:
        arr = gen_random(size)
        try:
            once = sort_fn(arr[:])
            if once is None:
                once = arr[:]
                sort_fn(once)
            twice = sort_fn(once[:])
            if twice is None:
                twice = once[:]
                sort_fn(twice)
            if once != twice:
                failures.append(f"NOT IDEMPOTENT at size {size}")
        except Exception as e:
            failures.append(f"IDEMPOTENT CRASH at size {size}: {e}")

    passed = len(failures) == 0
    if verbose:
        if passed:
            print(f"✅ All correctness checks passed")
        else:
            print(f"❌ {len(failures)} correctness failures:")
            for f in failures[:10]:
                print(f"   {f}")
            if len(failures) > 10:
                print(f"   ... and {len(failures) - 10} more")

    return passed, failures


# ============================================================
# PERFORMANCE BENCHMARKING
# ============================================================

def benchmark_sort(sort_fn, arr, repeats=BENCHMARK_REPEATS):
    """
    Benchmark a sort function on a given array.
    Returns (median_time_ms, peak_memory_kb).
    """
    times = []
    peak_mem = 0

    for _ in range(repeats):
        test_arr = arr[:]
        tracemalloc.start()
        
        start = time.perf_counter()
        result = sort_fn(test_arr)
        elapsed = time.perf_counter() - start
        
        _, peak = tracemalloc.get_traced_memory()
        tracemalloc.stop()
        
        peak_mem = max(peak_mem, peak)
        times.append(elapsed * 1000)  # Convert to ms

    times.sort()
    median_time = times[len(times) // 2]
    return median_time, peak_mem / 1024  # KB


def run_benchmarks(sort_fn, sizes=None, verbose=True):
    """
    Full performance benchmark across all distributions and sizes.
    Returns structured results dict.
    """
    if sizes is None:
        sizes = BENCHMARK_SIZES

    results = {}

    for dist_name, gen_fn in GENERATORS.items():
        results[dist_name] = {}
        for size in sizes:
            if verbose:
                print(f"  Benchmarking {dist_name} n={size:,}...", end=" ", flush=True)
            arr = gen_fn(size)
            median_ms, peak_kb = benchmark_sort(sort_fn, arr)
            results[dist_name][size] = {
                "time_ms": round(median_ms, 4),
                "memory_kb": round(peak_kb, 2),
            }
            if verbose:
                print(f"{median_ms:.2f}ms, {peak_kb:.1f}KB")

    return results


def compute_composite_score(candidate_results, baseline_results, verbose=True):
    """
    Compute the composite score: weighted average of normalized times.
    Score of 1.0 = matches baseline. Lower = better.
    """
    # Use the largest benchmark size for scoring
    score_size = max(BENCHMARK_SIZES)
    
    weighted_sum = 0.0
    penalties = 0.0
    details = {}

    for dist_name, weight in DISTRIBUTION_WEIGHTS.items():
        cand_time = candidate_results[dist_name][score_size]["time_ms"]
        # Handle JSON string keys from baseline file
        base_key = score_size if score_size in baseline_results[dist_name] else str(score_size)
        base_time = baseline_results[dist_name][base_key]["time_ms"]

        if base_time == 0:
            normalized = 1.0  # Avoid division by zero
        else:
            normalized = cand_time / base_time

        weighted_sum += weight * normalized
        details[dist_name] = {
            "candidate_ms": cand_time,
            "baseline_ms": base_time,
            "normalized": round(normalized, 4),
            "weight": weight,
            "contribution": round(weight * normalized, 4),
        }

        # Catastrophic regression penalty: >3x baseline on any distribution
        if normalized > 3.0:
            penalties += 0.10
            if verbose:
                print(f"  ⚠️  Catastrophic regression on {dist_name}: {normalized:.2f}x baseline")

    # Memory penalty: check if candidate uses >2x baseline memory
    for dist_name in DISTRIBUTION_WEIGHTS:
        cand_mem = candidate_results[dist_name][score_size]["memory_kb"]
        base_key = score_size if score_size in baseline_results[dist_name] else str(score_size)
        base_mem = baseline_results[dist_name][base_key]["memory_kb"]
        if base_mem > 0 and cand_mem > 2 * base_mem:
            penalties += 0.05
            if verbose:
                print(f"  ⚠️  Memory penalty on {dist_name}: {cand_mem:.0f}KB vs {base_mem:.0f}KB baseline")
            break  # Only apply once

    composite = weighted_sum + penalties

    if verbose:
        print(f"\n{'Distribution':<18} {'Weight':>6} {'Candidate':>10} {'Baseline':>10} {'Ratio':>8}")
        print("-" * 56)
        for dist_name, d in details.items():
            marker = " ⚠" if d["normalized"] > 1.5 else " ✅" if d["normalized"] < 1.0 else ""
            print(f"{dist_name:<18} {d['weight']:>6.2f} {d['candidate_ms']:>9.2f}ms {d['baseline_ms']:>9.2f}ms {d['normalized']:>7.4f}{marker}")
        print("-" * 56)
        print(f"{'Weighted score:':<18} {weighted_sum:.6f}")
        if penalties > 0:
            print(f"{'Penalties:':<18} +{penalties:.2f}")
        print(f"{'COMPOSITE:':<18} {composite:.6f}")

    return {
        "composite": round(composite, 6),
        "weighted_sum": round(weighted_sum, 6),
        "penalties": round(penalties, 2),
        "details": details,
    }


# ============================================================
# MODULE LOADING
# ============================================================

def load_sort_function(module_path, function_name="sort"):
    """Load a sort function from a Python file."""
    spec = importlib.util.spec_from_file_location("candidate_module", module_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)

    if not hasattr(module, function_name):
        raise AttributeError(f"Module {module_path} has no function '{function_name}'")

    return getattr(module, function_name)


def load_baseline():
    """Load or generate baseline results using Python's sorted()."""
    baseline_path = Path(__file__).parent / "baseline_results.json"

    # Always regenerate if file doesn't exist
    if baseline_path.exists():
        with open(baseline_path) as f:
            return json.load(f)

    print("Generating baseline results (Python sorted())...")
    results = run_benchmarks(sorted, verbose=True)

    with open(baseline_path, "w") as f:
        json.dump(results, f, indent=2)

    return results


# ============================================================
# MAIN — Entry point
# ============================================================

def main():
    import argparse
    parser = argparse.ArgumentParser(description="Sorting Algorithm Evaluation Harness")
    parser.add_argument("--module", default="candidate.py", help="Path to module with sort() function")
    parser.add_argument("--function", default="sort", help="Name of the sort function")
    parser.add_argument("--baselines", action="store_true", help="Run baseline benchmarks only")
    parser.add_argument("--quick", action="store_true", help="Quick correctness check only")
    parser.add_argument("--json", action="store_true", help="Output results as JSON")
    parser.add_argument("--sizes", type=str, default=None, help="Comma-separated benchmark sizes")
    args = parser.parse_args()

    if args.baselines:
        print("=" * 60)
        print("BASELINE BENCHMARKS — Python sorted() (Powersort/Timsort)")
        print("=" * 60)
        results = run_benchmarks(sorted, verbose=True)
        baseline_path = Path(__file__).parent / "baseline_results.json"
        with open(baseline_path, "w") as f:
            json.dump(results, f, indent=2)
        print(f"\nBaseline saved to {baseline_path}")
        return

    # Load candidate
    module_path = Path(__file__).parent / args.module
    if not module_path.exists():
        print(f"❌ Module not found: {module_path}")
        sys.exit(1)

    print(f"Loading sort function from {module_path}...")
    try:
        sort_fn = load_sort_function(str(module_path), args.function)
    except Exception as e:
        print(f"❌ Failed to load: {e}")
        sys.exit(1)

    # Step 1: Correctness
    print("\n" + "=" * 60)
    print("PHASE 1: CORRECTNESS VERIFICATION")
    print("=" * 60)
    passed, failures = verify_correctness(sort_fn, verbose=True)

    if not passed:
        result = {
            "correct": False,
            "failures": failures[:10],
            "composite": None,
            "status": "crash",
        }
        if args.json:
            print(json.dumps(result, indent=2))
        print("\n❌ CORRECTNESS FAILED — Aborting benchmark")
        sys.exit(1)

    if args.quick:
        print("\n✅ Quick correctness check passed")
        if args.json:
            print(json.dumps({"correct": True, "status": "quick_pass"}))
        return

    # Step 2: Benchmarks
    print("\n" + "=" * 60)
    print("PHASE 2: PERFORMANCE BENCHMARKS")
    print("=" * 60)

    sizes = BENCHMARK_SIZES
    if args.sizes:
        sizes = [int(s.strip()) for s in args.sizes.split(",")]

    candidate_results = run_benchmarks(sort_fn, sizes=sizes, verbose=True)

    # Step 3: Composite score
    print("\n" + "=" * 60)
    print("PHASE 3: COMPOSITE SCORE")
    print("=" * 60)

    baseline_results = load_baseline()
    score = compute_composite_score(candidate_results, baseline_results, verbose=True)

    # Summary
    print("\n" + "=" * 60)
    print("SUMMARY")
    print("=" * 60)
    print(f"correct:        True")
    print(f"composite:      {score['composite']:.6f}")
    print(f"penalties:      {score['penalties']:.2f}")
    print(f"status:         {'keep' if score['composite'] < 1.0 else 'discard'}")

    # Output JSON for machine parsing
    full_result = {
        "correct": True,
        "composite": score["composite"],
        "penalties": score["penalties"],
        "details": score["details"],
        "candidate_results": candidate_results,
        "status": "keep" if score["composite"] < 1.0 else "discard",
    }

    result_path = Path(__file__).parent / "last_result.json"
    with open(result_path, "w") as f:
        json.dump(full_result, f, indent=2)

    if args.json:
        print(json.dumps(full_result, indent=2))


if __name__ == "__main__":
    main()
