# Strategies — Research State Tracker (C Rewrite)

## Current Best
- **Algorithm:** qsort baseline
- **Composite:** ~1.000
- **Commit:** (initial)

## Baseline Performance (qsort on MacBook Air M1, -O2)
| Distribution | n=100K time |
|---|---|
| random | 7711 us |
| nearly_sorted | 1948 us |
| few_unique | 1367 us |
| sorted_asc | 348 us |
| sorted_desc | 1590 us |
| organ_pipe | 3442 us |
| random_tail | 4271 us |
| sawtooth | 2011 us |
| all_equal | 162 us |
| pipe_reversed | 3454 us |

## Key Observations
- qsort uses comparison function pointer → indirect call overhead on every comparison
- Inlined comparisons alone should give ~10-20% improvement
- sorted_asc is already fast (348 us) — hard to beat
- organ_pipe and pipe_reversed are slow (~3.4ms) — opportunities for adaptive detection
- random at 7.7ms — radix sort could potentially beat this (O(n) vs O(n log n))

## Incubating
_(none yet — fresh start)_

## Graduated
_(none yet)_

## Graveyard
_(none yet)_

## Insights
- (from Python experiments) Pattern detection via sampling is cheap and effective
- (from Python experiments) Dispatching to specialized algorithms per distribution wins

## Next Actions
1. Establish baseline with current qsort wrapper
2. First experiment: inline comparison (eliminate function pointer overhead)
3. Then: implement pdqsort or introsort with inline comparisons
