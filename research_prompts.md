# Research Prompts — Creative Ideas for Explorer Mode (C)

## High-Priority: Known Winners

1. **Implement pdqsort (Pattern-Defeating Quicksort)** — Rust's default unstable sort. Detects sorted/reverse/equal patterns for O(n) best case. Branchless partitioning. Heapsort fallback. This is the algorithm to beat in modern sorting.

2. **Implement introsort with dual-pivot partitioning** — Java's approach: two pivots create 3 partitions, reducing average comparisons by ~5% vs single-pivot.

3. **LSD Radix sort (base-256)** — O(n) for 32-bit integers. 4 passes, 256 buckets each. Study baselines.c for reference. The key question: can you beat comparison-based qsort on random data?

4. **Adaptive mergesort with natural run detection** — Timsort's core idea in C: scan for ascending/descending runs, merge intelligently. Should destroy on nearly_sorted, organ_pipe, sorted_asc/desc.

## Cache & Memory Optimization

5. **Block partition quicksort** — Buffer comparison results in small arrays to avoid branch mispredictions. Process blocks of 64-128 elements, store indices, then rearrange. Key insight from BlockQuicksort paper.

6. **Cache-oblivious merge sort** — Recursive structure naturally fits cache hierarchy. Use funnel-merge for optimal cache behavior at all levels.

7. **In-place merge using block rotation** — WikiSort/GrailSort approach. Avoid malloc entirely. Rotate blocks to merge without extra memory.

8. **Tiled radix sort** — Process data in cache-line-sized tiles. Scatter phase writes to 256 buckets but tiles keep writes local.

## Hybrid & Adaptive Strategies

9. **Entropy-based dispatch** — Sample first ~64 elements. Estimate unique count. Few unique → counting sort. Sorted → detect and shortcut. Random → quicksort. Small range integers → radix.

10. **Three-way partitioning (Dutch National Flag)** — Critical for few_unique and all_equal. Partition into <pivot, =pivot, >pivot. Eliminates redundant comparisons on duplicates.

11. **Dual-algorithm: radix for random, quicksort for structured** — Sample the data. If it looks uniformly distributed → radix sort (O(n)). If it shows structure (runs, duplicates) → adaptive quicksort.

12. **Powersort merge policy** — When using run-based mergesort, use the mathematically optimal merge ordering from Powersort (now in CPython 3.11+).

## Small-Array Optimization

13. **Sorting networks for n ≤ 16** — Hardcoded optimal comparison sequences. Branchless using conditional moves. Used as base case. AlphaDev found novel networks that beat LLVM's.

14. **Unrolled insertion sort** — For n ≤ 32, fully unrolled insertion with sentinels. Eliminates branch overhead.

15. **SWAP-based sort for n ≤ 8** — Hardcoded sequences: sort2, sort3, sort4, ... sort8. All branchless using `tmp = (a<b) ? a : b` style conditional moves.

## Branchless Techniques

16. **Branchless comparison and swap** — `int mn = a < b ? a : b; int mx = a + b - mn;` — the compiler can use cmov instead of branch.

17. **Branchless partition** — Instead of `if (arr[i] < pivot) swap`, compute mask and accumulate indices. Process in blocks.

18. **Predicated moves in merge** — During merge phase, avoid `if` on comparisons. Use arithmetic to select source.

## Radical Ideas

19. **Learned CDF sort for integers** — Sample ~1% of array, fit a piecewise-linear CDF. Use model to predict bucket for each element. Fix up with insertion sort. Near-O(n) on smooth distributions.

20. **Self-profiling sort** — Run first 1000 elements through a quick analysis: check sortedness, unique count, range. Build a dispatch table. Execute optimal algorithm per detected pattern.

21. **Multi-pivot sample sort** — Choose 7-15 pivots from a sample. Single-pass classification into buckets (branchless binary search tree over pivots). Recurse. Inspired by IPS4o.

22. **Parallel prefix merge** — When merging two sorted arrays, use the structure of the merge to predict where elements go, reducing actual data movement.

23. **Compressed comparison sort** — For few_unique: don't sort individual elements. Build (value, count) pairs, sort those, then expand. O(k log k + n) where k = unique count.

24. **Run-adaptive radix sort** — Check if data is partially sorted. If many natural runs exist, use merge-based approach. If random, switch to radix. The check is O(n) with a single pass.

25. **Fractal quicksort** — Different pivot selection at each recursion depth: ninther at top, median-of-3 in middle, first element at bottom. Adapts overhead to partition size.

---

## How to Use

1. Pick a prompt — prioritize 1-4 (known winners) first
2. Implement in candidate.c
3. Test and benchmark
4. Log results and insights in strategies.md
5. Even failed approaches teach — note what killed them
