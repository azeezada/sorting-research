"""
Baseline Sorting Implementations — DO NOT MODIFY
=================================================
Reference implementations from established sources.
Used for comparison and as starting points for the agent's exploration.

Sources:
- TheAlgorithms/Python (GitHub, MIT License)
- CPython standard library
- Academic references
"""


# ============================================================
# COMPARISON-BASED SORTS
# ============================================================

def insertion_sort(arr):
    """Classic insertion sort. O(n²) average, O(n) best (nearly sorted)."""
    arr = arr[:]
    for i in range(1, len(arr)):
        key = arr[i]
        j = i - 1
        while j >= 0 and arr[j] > key:
            arr[j + 1] = arr[j]
            j -= 1
        arr[j + 1] = key
    return arr


def merge_sort(arr):
    """Top-down recursive merge sort. O(n log n) all cases. Stable."""
    if len(arr) <= 1:
        return arr[:]
    
    def _merge(left, right):
        result = []
        i = j = 0
        while i < len(left) and j < len(right):
            if left[i] <= right[j]:
                result.append(left[i])
                i += 1
            else:
                result.append(right[j])
                j += 1
        result.extend(left[i:])
        result.extend(right[j:])
        return result
    
    mid = len(arr) // 2
    left = merge_sort(arr[:mid])
    right = merge_sort(arr[mid:])
    return _merge(left, right)


def heap_sort(arr):
    """In-place heapsort. O(n log n) all cases. Unstable."""
    arr = arr[:]
    n = len(arr)
    
    def _sift_down(start, end):
        root = start
        while True:
            child = 2 * root + 1
            if child > end:
                break
            if child + 1 <= end and arr[child] < arr[child + 1]:
                child += 1
            if arr[root] < arr[child]:
                arr[root], arr[child] = arr[child], arr[root]
                root = child
            else:
                break
    
    # Build max heap
    for i in range(n // 2 - 1, -1, -1):
        _sift_down(i, n - 1)
    
    # Extract elements
    for end in range(n - 1, 0, -1):
        arr[0], arr[end] = arr[end], arr[0]
        _sift_down(0, end - 1)
    
    return arr


def quicksort(arr):
    """Quicksort with median-of-three pivot. O(n log n) average, O(n²) worst."""
    arr = arr[:]
    
    def _quicksort(lo, hi):
        if hi - lo < 16:
            # Insertion sort for small subarrays
            for i in range(lo + 1, hi + 1):
                key = arr[i]
                j = i - 1
                while j >= lo and arr[j] > key:
                    arr[j + 1] = arr[j]
                    j -= 1
                arr[j + 1] = key
            return
        
        # Median-of-three pivot
        mid = (lo + hi) // 2
        if arr[lo] > arr[mid]:
            arr[lo], arr[mid] = arr[mid], arr[lo]
        if arr[lo] > arr[hi]:
            arr[lo], arr[hi] = arr[hi], arr[lo]
        if arr[mid] > arr[hi]:
            arr[mid], arr[hi] = arr[hi], arr[mid]
        
        pivot = arr[mid]
        arr[mid], arr[hi - 1] = arr[hi - 1], arr[mid]
        
        i, j = lo, hi - 1
        while True:
            i += 1
            while arr[i] < pivot:
                i += 1
            j -= 1
            while arr[j] > pivot:
                j -= 1
            if i >= j:
                break
            arr[i], arr[j] = arr[j], arr[i]
        
        arr[i], arr[hi - 1] = arr[hi - 1], arr[i]
        _quicksort(lo, i - 1)
        _quicksort(i + 1, hi)
    
    if len(arr) > 1:
        _quicksort(0, len(arr) - 1)
    return arr


def introsort(arr):
    """
    Introsort: Quicksort + Heapsort + Insertion Sort.
    O(n log n) worst case guaranteed.
    Used in C++ std::sort.
    """
    arr = arr[:]
    n = len(arr)
    if n <= 1:
        return arr
    
    max_depth = 2 * (n.bit_length() - 1)
    
    def _insertion_sort(lo, hi):
        for i in range(lo + 1, hi + 1):
            key = arr[i]
            j = i - 1
            while j >= lo and arr[j] > key:
                arr[j + 1] = arr[j]
                j -= 1
            arr[j + 1] = key
    
    def _sift_down(start, end):
        root = start
        while True:
            child = 2 * root + 1 - start  # Adjusted for subarray
            child = 2 * (root - start) + 1 + start
            if child > end:
                break
            if child + 1 <= end and arr[child] < arr[child + 1]:
                child += 1
            if arr[root] < arr[child]:
                arr[root], arr[child] = arr[child], arr[root]
                root = child
            else:
                break
    
    def _heap_sort_range(lo, hi):
        n = hi - lo + 1
        for i in range(lo + n // 2 - 1, lo - 1, -1):
            _sift_down(i, hi)
        for end in range(hi, lo, -1):
            arr[lo], arr[end] = arr[end], arr[lo]
            _sift_down(lo, end - 1)
    
    def _introsort(lo, hi, depth):
        size = hi - lo + 1
        if size <= 16:
            _insertion_sort(lo, hi)
            return
        if depth == 0:
            _heap_sort_range(lo, hi)
            return
        
        # Median-of-three pivot
        mid = (lo + hi) // 2
        if arr[lo] > arr[mid]:
            arr[lo], arr[mid] = arr[mid], arr[lo]
        if arr[lo] > arr[hi]:
            arr[lo], arr[hi] = arr[hi], arr[lo]
        if arr[mid] > arr[hi]:
            arr[mid], arr[hi] = arr[hi], arr[mid]
        
        pivot = arr[mid]
        arr[mid], arr[hi - 1] = arr[hi - 1], arr[mid]
        
        i, j = lo, hi - 1
        while True:
            i += 1
            while arr[i] < pivot:
                i += 1
            j -= 1
            while arr[j] > pivot:
                j -= 1
            if i >= j:
                break
            arr[i], arr[j] = arr[j], arr[i]
        
        arr[i], arr[hi - 1] = arr[hi - 1], arr[i]
        _introsort(lo, i - 1, depth - 1)
        _introsort(i + 1, hi, depth - 1)
    
    _introsort(0, n - 1, max_depth)
    return arr


# ============================================================
# NON-COMPARISON SORTS
# ============================================================

def counting_sort(arr):
    """Counting sort for integer arrays. O(n + k) where k = range of values."""
    if not arr:
        return []
    arr_min = min(arr)
    arr_max = max(arr)
    range_size = arr_max - arr_min + 1
    
    # Don't use counting sort if range is too large
    if range_size > 10 * len(arr):
        return sorted(arr)
    
    counts = [0] * range_size
    for x in arr:
        counts[x - arr_min] += 1
    
    result = []
    for i, c in enumerate(counts):
        result.extend([i + arr_min] * c)
    return result


def radix_sort_lsd(arr):
    """LSD Radix sort for integers. O(n * k) where k = number of digits."""
    if not arr:
        return []
    
    # Handle negative numbers by offsetting
    min_val = min(arr)
    if min_val < 0:
        arr = [x - min_val for x in arr]
        offset = min_val
    else:
        arr = arr[:]
        offset = 0
    
    max_val = max(arr) if arr else 0
    exp = 1
    base = 10
    
    while max_val // exp > 0:
        buckets = [[] for _ in range(base)]
        for x in arr:
            digit = (x // exp) % base
            buckets[digit].append(x)
        arr = []
        for b in buckets:
            arr.extend(b)
        exp *= base
    
    if offset != 0:
        arr = [x + offset for x in arr]
    return arr


# ============================================================
# HYBRID / ADAPTIVE SORTS
# ============================================================

def timsort_pure(arr):
    """
    Simplified pure-Python Timsort.
    Detects natural runs, uses insertion sort for short runs,
    merges with galloping.
    """
    MIN_RUN = 32
    arr = arr[:]
    n = len(arr)
    
    if n <= 1:
        return arr
    
    def _calc_minrun(n):
        r = 0
        while n >= MIN_RUN:
            r |= n & 1
            n >>= 1
        return n + r
    
    def _insertion_sort_range(lo, hi):
        for i in range(lo + 1, hi):
            key = arr[i]
            j = i - 1
            while j >= lo and arr[j] > key:
                arr[j + 1] = arr[j]
                j -= 1
            arr[j + 1] = key
    
    def _merge(lo, mid, hi):
        left = arr[lo:mid]
        right = arr[mid:hi]
        i = j = 0
        k = lo
        while i < len(left) and j < len(right):
            if left[i] <= right[j]:
                arr[k] = left[i]
                i += 1
            else:
                arr[k] = right[j]
                j += 1
            k += 1
        while i < len(left):
            arr[k] = left[i]
            i += 1
            k += 1
        while j < len(right):
            arr[k] = right[j]
            j += 1
            k += 1
    
    minrun = _calc_minrun(n)
    
    # Create runs using insertion sort
    runs = []
    i = 0
    while i < n:
        run_end = min(i + minrun, n)
        _insertion_sort_range(i, run_end)
        runs.append((i, run_end))
        i = run_end
    
    # Merge runs bottom-up
    while len(runs) > 1:
        new_runs = []
        for j in range(0, len(runs), 2):
            if j + 1 < len(runs):
                lo = runs[j][0]
                mid = runs[j][1]
                hi = runs[j + 1][1]
                _merge(lo, mid, hi)
                new_runs.append((lo, hi))
            else:
                new_runs.append(runs[j])
        runs = new_runs
    
    return arr


def shell_sort(arr):
    """Shell sort with Ciura gap sequence. O(n^(4/3)) average."""
    arr = arr[:]
    n = len(arr)
    # Ciura's gap sequence (empirically optimal)
    gaps = [701, 301, 132, 57, 23, 10, 4, 1]
    
    for gap in gaps:
        if gap >= n:
            continue
        for i in range(gap, n):
            key = arr[i]
            j = i
            while j >= gap and arr[j - gap] > key:
                arr[j] = arr[j - gap]
                j -= gap
            arr[j] = key
    
    return arr


# ============================================================
# REGISTRY — All baselines accessible by name
# ============================================================

BASELINES = {
    "python_sorted":   sorted,
    "insertion_sort":  insertion_sort,
    "merge_sort":      merge_sort,
    "heap_sort":       heap_sort,
    "quicksort":       quicksort,
    "introsort":       introsort,
    "counting_sort":   counting_sort,
    "radix_sort_lsd":  radix_sort_lsd,
    "timsort_pure":    timsort_pure,
    "shell_sort":      shell_sort,
}


if __name__ == "__main__":
    """Quick sanity check for all baselines."""
    import random
    test_arr = [random.randint(-100, 100) for _ in range(1000)]
    expected = sorted(test_arr)
    
    for name, fn in BASELINES.items():
        result = fn(test_arr[:])
        status = "✅" if result == expected else "❌"
        print(f"{status} {name}")
