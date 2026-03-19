"""
Candidate Sorting Algorithm — THE FILE THE AGENT MODIFIES
==========================================================
Experiment 5: Precise Counter sort for few_unique detection
- Sample 32 points to estimate unique count (0.002ms overhead)
- If 2-12 unique int values: use Counter sort (saves ~30% on few_unique)
- If 1 unique (all_equal): use sorted() — Timsort is fast here
- Otherwise: sorted()

Counter sort wins because:
- Counter() is C code: fast histogram
- For 10 unique values, reconstruction is trivial
- sorted() on 100k elements takes 5.6ms; Counter takes 2.6ms

Key weights: few_unique=0.12, all_equal=0.03
"""
from collections import Counter


def sort(arr):
    n = len(arr)
    if n < 256:
        return sorted(arr)
    
    # Sample 32 evenly spaced points to estimate unique count
    step = n >> 5  # n // 32
    seen = set()
    i = 0
    while i < n:
        seen.add(arr[i])
        if len(seen) > 12:
            break
        i += step
    
    num_unique = len(seen)
    
    # 1 unique value: all_equal or near it — sorted() handles in 0.34ms (Timsort fast)
    # > 12 unique values: not few_unique, sorted() wins
    if num_unique <= 1 or num_unique > 12:
        return sorted(arr)
    
    # 2-12 unique values: likely few_unique distribution
    # Use Counter sort if data is integer
    sample_val = next(iter(seen))
    if not isinstance(sample_val, int):
        # Non-integer: sorted() fallback
        return sorted(arr)
    
    # Counter sort: O(n) histogram + O(k) reconstruction where k is tiny
    counts = Counter(arr)
    mn = min(counts)
    mx = max(counts)
    result = []
    for k in range(mn, mx + 1):
        c = counts.get(k)
        if c:
            result += [k] * c
    return result
