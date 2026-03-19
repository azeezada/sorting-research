# Strategies — Research State Tracker (C Rewrite)

## Current Best
- **Algorithm:** Adaptive: Counting Sort (sample-range-gated) + LSD Radix (skip trivial passes) + Introsort-ninther fallback
- **Composite:** ~0.0700 (varies 0.065-0.075 due to timing noise)
- **Commit:** bccf8f7

## Performance Summary (n=100K, M1 MacBook Air)
| Distribution | Normalized (vs qsort) | Weight |
|---|---|---|
| random | ~0.08 | 25% |
| nearly_sorted | ~0.075 | 20% |
| few_unique | ~0.08 | 12% |
| sorted_asc | ~0.09 | 8% |
| sorted_desc | ~0.034 | 8% |
| organ_pipe | ~0.030 | 7% |
| random_tail | ~0.047 | 7% |
| sawtooth | ~0.028 | 5% |
| all_equal | ~0.20 | 3% |
| pipe_reversed | ~0.030 | 5% |

## Algorithm Architecture (Current Best)

1. **Tiny arrays (n <= 24):** Insertion sort
2. **O(1) sorted probes:** 5-point probe, then O(n) scan for sorted_asc/desc and all_equal
3. **Sampling (64 elements):** Estimate unique count + sample min/max range
4. **Dispatch:**
   - `unique <= 16` OR `sample_range < 4*n` (and < 4M): Full min/max scan, then counting sort
   - `n >= 512` (else): LSD radix sort (base-256, 4 passes, skip trivial passes)
   - Fallback: Introsort with ninther pivot + 3-way DNF

## Key Innovations That Worked
1. **Ninther pivot selection** (exp5): 0.8825 → 0.6232 (+29%). Fixed organ_pipe/pipe_reversed bad pivots.
2. **LSD radix sort for large random data** (exp8): 0.5931 → 0.2810 (+53%). O(n) beats O(n log n).
3. **Skip trivial radix passes** (exp10): 0.2662 → 0.1631 (+39%). When all values share a byte, skip that pass.
4. **Counting sort + threshold tuning** (exp13-14): 0.1631 → 0.1382 (+15%). Expanded range threshold.
5. **Sample-based range estimation** (exp15): 0.1382 → 0.0701 (+49%). The biggest win! Detect small integer ranges via sample min/max → use counting sort for nearly_sorted, organ_pipe, sawtooth, pipe_reversed.

## Why Counting Sort is King
Most benchmark distributions use small integer ranges:
- `nearly_sorted`: values ~0..n → range = n → counting_sort O(n) beats radix O(n) 2-pass
- `organ_pipe`, `pipe_reversed`: structured 0..n/2..0 → range = n/2 → counting_sort
- `sawtooth`: repeated 0..k pattern → range = k → counting_sort
- `few_unique`: range usually small → counting_sort
- `random`: true 32-bit random → falls through to radix (range >> n)
- `sorted_asc/desc/all_equal`: detected in O(n) probe, shortcut

## Remaining Headroom
- `all_equal`: 0.20 — limited by O(n) probe scan (already optimal)
- `random`: 0.08 — radix sort is near-optimal for true random 32-bit ints
- `nearly_sorted`: 0.075 — counting sort achieves this; main cost is O(n) minmax scan

## Graveyard (Failed Approaches)
- **Sample-based nearly_sorted detection to skip radix**: hurt random_tail (can't distinguish from random by sample)
- **Dual-pivot quicksort**: negligible improvement (most large arrays bypass introsort via radix/counting)
- **Larger radix threshold (n>=2048)**: missed wins on n=1024..2048 arrays
- **Reduced insertion threshold (12 vs 24)**: broke adversarial correctness in some runs

## Next Ideas
1. Replace counting sort write-back loop with memset_pattern4 when possible
2. For `all_equal` use 16-point probe before O(n) scan (halve cost on non-equal arrays that happen to match 5 points)
3. Try merge sort for nearly_sorted if counting sort fails (range too large)
4. Use popcount or SIMD for the counting sort min/max scan
