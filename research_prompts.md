# Research Prompts — Creative Ideas for Explorer Mode

These are provocative "what if" questions to seed novel approaches.
When in Explorer mode, pick one and run with it for 3-5 iterations.

## Hybrid & Adaptive Strategies

1. **Entropy-based switching**: Sample the first ~1% of data, estimate entropy. Low entropy → counting/radix. High entropy → comparison sort. Medium → hybrid.

2. **Run-length profiling**: Scan for natural runs (ascending/descending). Many short runs → quicksort. Few long runs → natural merge sort. One run → already sorted, return.

3. **Duplicate detector**: Count unique values in a sample. If < sqrt(n) unique → switch to counting sort or 3-way partition. Common in real databases.

4. **Presortedness-aware quicksort**: Before partitioning, check if the subarray has few inversions (sample-based). If nearly sorted → use insertion sort even for larger subarrays.

5. **pdqsort in Python**: Implement pattern-defeating quicksort — detect sorted/reverse/equal patterns and shortcut. Use heapsort fallback for depth limit.

## Data Structure Approaches

6. **Tournament tree sort**: Build a tournament/winner tree for efficient repeated minimum extraction. May beat heapsort on cache behavior.

7. **B-tree sort**: Insert elements into a B-tree-like structure sized for cache lines, then in-order traverse. Cache-oblivious.

8. **Skip list sort**: Build a skip list (O(n log n) inserts) then traverse. Different memory access pattern than comparison sorts.

9. **Trie-based sort for integers**: Convert to binary, insert into a trie, traverse. O(n * k) where k = bit width.

## Mathematical / Theoretical

10. **Learned CDF sorting**: Sample ~1% of elements, fit a linear/piecewise model of the CDF. Use the model to predict each element's position. Place elements at predicted positions, then fix up with insertion sort.

11. **Bucket sort with adaptive bucket count**: Choose bucket count based on data range and distribution. Use `max-min / n` to estimate density.

12. **Multi-pivot partitioning**: Instead of 1 pivot (quicksort) or 2 pivots (dual-pivot), use 3-7 pivots chosen from sample quantiles. More buckets = fewer recursion levels.

13. **Sorting by repeated halving**: Divide array by median into halves, recurse. Use median-of-medians for guaranteed O(n) median finding.

## Unconventional Ideas

14. **Gravity sort / Bead sort analog**: Map values to a matrix representation, "drop" beads. In practice: use columnar counting per digit position.

15. **Patience sorting**: Deal elements into piles (like patience card game), then merge piles. Naturally adapts to presortedness — number of piles = length of longest decreasing subsequence.

16. **Block merge sort (WikiSort)**: In-place stable merge sort using block rearrangement. Rotates blocks instead of using temporary arrays.

17. **Spread sort**: Hybrid of radix sort and comparison sort. Uses the most significant differing bits to bucket, then comparison sort within buckets.

18. **Library sort (gapped insertion)**: Insertion sort with gaps left in the array (like library shelves). Reduces shifts from O(n²) to O(n log n) amortized.

## Micro-optimization Ideas

19. **Branchless comparisons**: Replace `if a < b` with arithmetic: `(a - b) >> 63` gives 0 or -1. Build branchless min/max operations. Reduces branch mispredictions.

20. **Sentinel-based insertion sort**: Place a sentinel (minimum value) at position 0 to eliminate bounds checking in the inner loop. Saves one comparison per iteration.

21. **Unrolled merge**: Merge two sorted arrays but process 4 elements at a time instead of 1. Reduces loop overhead.

22. **Tail-call elimination**: Convert recursive quicksort to iterative with explicit stack. Recurse on smaller partition, loop on larger (limits stack depth).

23. **Median approximation**: For pivot selection, use "ninther" (median of three medians of three) on large arrays. Better pivot quality = more balanced partitions.

24. **Insertion sort with binary search**: Use binary search to find insertion point (reduces comparisons from O(n) to O(log n) per element), though shifts are still O(n).

## Radical Ideas

25. **Self-modifying sort**: At runtime, profile the first 1000 elements. Based on detected patterns, dynamically compose a sorting pipeline from building blocks.

26. **Sorting network generator**: For small fixed sizes (≤32), generate an optimal sorting network. Use as the base case for recursive sorts.

27. **Fractal sort**: Recursively partition using different strategies at each level — radix at top, quicksort in middle, insertion at bottom.

28. **Information-theoretic sort**: Track remaining entropy (lg of remaining permutations). Choose comparison that maximizes information gain (eliminates most permutations).

29. **Ensemble sort**: Run 3 different algorithms on small samples of the data. Pick the fastest one for the full sort.

30. **Reverse engineering Timsort's weaknesses**: Study what inputs make Python's sorted() slowest. Build an algorithm that specifically targets those distributions.

---

## How to Use These

1. Pick a prompt that excites you
2. Sketch the approach in `strategies.md` under "Incubating"
3. Implement a v1 in `candidate.py`
4. Run evaluation — if within 30% of baseline, iterate
5. After 3-5 iterations, graduate or abandon
6. Even abandoned ideas may have useful sub-components — note them
