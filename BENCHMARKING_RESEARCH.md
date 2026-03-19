# State-of-the-Art Sorting Algorithms and Adversarial Benchmarking Research

**Date:** 2026-03-19  
**Purpose:** Comprehensive analysis for competitive sorting algorithm development  
**Context:** Our algorithm shows composite 0.07 (14x faster than qsort), but qsort is not SOTA

---

## Part 1: State of the Art Analysis

### 1.1 What Sorting Algorithms Do Major Libraries Actually Use?

#### GCC libstdc++ `std::sort`
- **Algorithm:** Introsort (hybrid of quicksort, heapsort, and insertion sort)
- **Details:** 
  - Begins with quicksort using median-of-3 pivot selection
  - Falls back to heapsort when recursion depth exceeds 2×log₂(n) to guarantee O(n log n)
  - Switches to insertion sort for partitions ≤16 elements
  - Uses Hoare-style partitioning
- **Source:** Based on SGI STL implementation, refined over time

#### LLVM libc++ `std::sort`
- **Algorithm:** Introsort variant (recently updated)
- **Changes (2022):** Google contributed significant updates including:
  - BlockQuicksort-derived partition for better branchless operation
  - Improved small-sort using sorting networks
  - Better pivot selection strategies
- **Reference:** Danlark's blog "Changing std::sort at Google's Scale and Beyond" (2022)

#### MSVC STL `std::sort`
- **Algorithm:** Introsort with proprietary optimizations
- **Details:**
  - Uses median-of-3 for pivot selection
  - Insertion sort threshold around 32 elements
  - Heapsort fallback after depth limit
  - Has been less aggressive about modern optimizations compared to GCC/Clang

#### Boost.Sort
- **Multiple Algorithms Available:**
  | Algorithm | Stable | Extra Memory | Complexity | Method |
  |-----------|--------|--------------|------------|--------|
  | spreadsort | No | key_length | O(N√logN) to O(N×key_length) | Hybrid radix sort |
  | pdqsort | No | O(log N) | O(N log N) worst | Comparison |
  | spinsort | Yes | O(N/2) | O(N log N) | Comparison |
  | flat_stable_sort | Yes | ~1% of data | O(N log N) | Comparison |

- **Parallel Algorithms:** block_indirect_sort, sample_sort, parallel_stable_sort

#### Rust's `slice::sort` and `sort_unstable`

##### `slice::sort` (Stable)
- **Algorithm:** Now uses **driftsort** (as of Rust 1.75+)
- **Previous:** timsort variant
- **driftsort Details:**
  - Designed by Lukas Bergdoll and Orson Peters
  - Hybrid of natural merge sort with galloping
  - Efficient O(N) for presorted and reverse-sorted data
  - Requires O(N/2) auxiliary memory

##### `slice::sort_unstable`
- **Algorithm:** Now uses **ipnsort** (Instruction-Parallel-Network-Sort)
- **Previous:** pdqsort port
- **ipnsort Details (2024):**
  - Novel branchless Lomuto partition with cyclic permutation
  - Sorting networks for small arrays (≤32 elements)
  - Recursive sqrt(N) sampling for pivot selection (from glidesort)
  - O(N×log(K)) for K distinct values (Zipfian optimization)
  - Simple 2×log₂(N) depth limit with branchless heapsort fallback
  - No SIMD - relies on ILP (instruction-level parallelism)

### 1.2 What Makes pdqsort Special? Why Did Rust Adopt It?

**pdqsort (Pattern-Defeating Quicksort)** by Orson Peters (2016)

#### Key Innovations:

1. **BlockQuicksort-Derived Partition**
   - Processes elements in blocks of ~128 elements
   - Stores comparison outcomes in a buffer, then rearranges
   - Achieves near-zero branch mispredictions
   - ~80% speedup over GCC's std::sort for random integers

2. **Pattern Detection**
   - Partial insertion sort for nearly-sorted inputs (≤5 out-of-order elements)
   - O(N) for fully ascending/descending data
   - Ancestor pivot tracking for duplicate handling

3. **Adaptive Fallback**
   - Tracks partition effectiveness
   - Switches to heapsort after detecting bad partitions
   - Deterministic behavior (no RNG for pivot selection)

4. **Why Rust Adopted It:**
   - Generic over comparison function (not SIMD-dependent)
   - In-place with O(log N) stack space
   - No worst-case O(N²) vulnerability
   - Good performance across diverse input patterns
   - Clean, well-documented implementation

#### pdqsort → ipnsort Evolution:

| Aspect | pdqsort | ipnsort |
|--------|---------|---------|
| Partition | BlockQuicksort (Hoare) | Lomuto branchless cyclic |
| Small sort | Insertion sort | Sorting networks + bidirectional merge |
| Pivot | Median-of-3 or pseudo-median-of-9 | Recursive sqrt(N) sampling |
| Pattern detection | Partial insertion sort | Dedicated scan + early exit |
| Fallback trigger | Effectiveness tracking | Simple depth limit |
| Heapsort | Branchy | Branchless |

### 1.3 Best Known Algorithms by Distribution Type

| Distribution | Best Algorithm | Why |
|-------------|----------------|-----|
| Random integers | vqsort (AVX-512), ska_sort (radix), ipnsort (generic) | SIMD exploits data-level parallelism; radix is O(N×k) |
| Random strings | pdqsort/ipnsort variants | Comparison-based needed for lexicographic |
| Nearly sorted | Timsort, driftsort | Exploit natural runs, O(N) best case |
| Few unique values | pdqsort, ipnsort | O(N×log(K)) via equal-element partitioning |
| Reverse sorted | Any adaptive sort | All SOTA handle this in O(N) |
| Zipfian | ipnsort, pdqsort | Ancestor pivot tracking |
| Adversarial | ipnsort, driftsort | Deterministic depth limits, no exploitable pivot selection |

### 1.4 Published Benchmarks Comparing Implementations

#### Voultapher's sort-research-rs (2024)
- **Tested:** 50+ implementations across C, C++, Rust
- **Hardware:** Zen 3, Haswell, Firestorm (Apple M1)
- **Key Findings:**
  - ipnsort 2-3x faster than std::sort_unstable for random u64 due to branchless partition
  - Cold benchmarks (i-cache misses) significantly favor ipnsort's careful inlining
  - Main memory bandwidth becomes limiting factor at 10M+ elements

#### BlockQuicksort Paper (2016) - Edelkamp & Weiß
- 80% speedup over GCC std::sort for random integers
- Slight loss to std::sort only for already-sorted inputs

#### Google's libc++ Work (2022)
- Up to 50% improvement in some cases after BlockQuicksort integration
- Focus on reducing branch mispredictions

#### IPS⁴o Paper (2017) - Sanders et al.
- 1.5x faster than BlockQuicksort (sequential)
- Up to 3x faster than closest in-place competitor (parallel)
- Requires auxiliary memory proportional to block_size × num_threads

---

## Part 2: Adversarial Input Research

### 2.1 Generating Adversarial Inputs for Quicksort

#### Median-of-3 Killer (M.D. McIlroy, 1999)

The classic "A Killer Adversary for Quicksort" constructs inputs that force O(N²) comparisons:

```c
// McIlroy's adversarial comparison function approach
// Observes which elements are being compared for pivot selection
// Constructs answers that force worst-case partitions

int adversarial_compare(const void *a, const void *b) {
    // Track pivot candidates
    // Return comparisons that make chosen pivots always smallest/largest
    // Force unbalanced partitions
}
```

**How It Works:**
1. The adversary observes which elements are compared during pivot selection
2. For median-of-3: identifies the three candidates
3. Returns comparison results that make the "median" actually be an extreme value
4. Results in 1:N-1 partition splits instead of balanced splits

**Implementation Pattern:**
```python
def generate_median_of_3_killer(n):
    """Generate input that defeats median-of-3 pivot selection"""
    # The key insight: control what comparisons return
    # to influence which element becomes the "median"
    
    # Classic pattern: values are assigned during sorting
    # to always make pivot selection choose poorly
    result = list(range(n))
    
    # Specific arrangements that exploit m-o-3:
    # - "Organ pipe": [1,3,5,...,n,...,6,4,2]
    # - "Sawtooth": repeating up-down patterns
    
    return result
```

### 2.2 Breaking Introsort's Pivot Selection

Introsort uses heapsort fallback, but can still be attacked:

#### Pre-Fallback Degradation
- Force maximum comparisons BEFORE depth limit triggers
- Each partition at depth d with poor pivots does O(N) work
- Total: O(N × depth_limit) = O(N × 2log(N)) extra work
- Still O(N log N), but with much larger constants

#### Attack Vectors:
1. **Depth Limit Manipulation:**
   - Construct inputs that oscillate between "good enough" and bad partitions
   - Delay heapsort trigger while accumulating overhead

2. **Pivot Selection Exploitation:**
   - Most introsorts use median-of-3
   - Same M-o-3 killers apply until depth limit

3. **Small-Sort Boundary Attacks:**
   - Many implementations use insertion sort for ≤16-32 elements
   - Construct inputs that maximize insertion sort comparisons at boundaries
   - Nearly-sorted with one bad element at beginning → O(N) per small partition

### 2.3 Pattern-Defeating Inputs

#### Pipe Organ Pattern
```
[1, 3, 5, 7, 9, 10, 8, 6, 4, 2]
     ↑ ascending ↑  ↑ descending ↑
```
- Defeats median-of-3 when samples hit both "ramps"
- Chosen "median" is actually at peak or valley

#### Anti-Quicksort Generator

```python
def anti_quicksort(n):
    """
    Generate array that maximizes quicksort comparisons.
    Based on McIlroy's technique adapted for specific implementation.
    """
    result = [0] * n
    candidate = 0
    gas = n  # Number of "free" values to assign
    
    # Simulate quicksort's behavior
    # Assign values during "sorting" to force worst splits
    
    def compare(i, j):
        nonlocal candidate, gas
        if result[i] == 0 and result[j] == 0:
            # Both unassigned - assign to influence pivot selection
            if should_be_pivot_candidate(i, j):
                result[i] = candidate
                candidate += 1
                gas -= 1
            return result[i] - result[j] if result[i] else -1
        # ... more logic
    
    return result
```

#### Duplicate Exploitation
```
[5, 5, 5, 5, 1, 5, 5, 5, 5]
         ↑ single outlier
```
- If partition doesn't handle equal elements well, causes poor splits
- pdqsort's equal-partition specifically defends against this

### 2.4 How pdqsort Defends Against These Attacks

#### 1. Pattern Breaking After Bad Partitions
```cpp
if (partition_was_bad) {
    // Shuffle elements to disrupt adversarial patterns
    // Uses deterministic permutation based on partition index
    shuffle_elements(partition_region);
}
```

#### 2. Equal Element Handling
- Dedicated "equal partition" pass after detecting common elements
- Filters elements equal to pivot separately
- Prevents "Dutch national flag" problem

#### 3. Ancestor Pivot Tracking
- Remembers pivots from parent partitions
- Elements equal to ancestor pivots partitioned efficiently
- Achieves O(N×log(K)) for K unique values

#### 4. Deterministic Depth Limit
- Hard limit of 2×log₂(N) recursion depth
- Switches to heapsort (branchless in ipnsort)
- No amount of adversarial input can exceed O(N log N)

### 2.5 Additional Attack Patterns

#### Sawtooth Pattern
```
[1,2,3,4,5,1,2,3,4,5,1,2,3,4,5,...]
```
- Tests run detection
- Can confuse adaptive sorts

#### Almost-Sorted with Poison
```
[1,2,3,4,5,6,7,8,9,10,...,N-5, X, X, X, X, X]
                              ↑ 5 random elements at end
```
- Tests partial insertion sort limits
- ipnsort handles with 5-element limit

---

## Part 3: Rigorous Benchmarking Methodology

### 3.1 Avoiding Measurement Noise

#### CPU Frequency Scaling
```bash
# Disable frequency scaling (Linux)
sudo cpupower frequency-set -g performance
echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor

# Verify
cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq
```

#### ASLR (Address Space Layout Randomization)
```bash
# Disable temporarily for consistent cache behavior
echo 0 | sudo tee /proc/sys/kernel/randomize_va_space

# Or use -Wl,--no-pie when linking
```

#### Processor Affinity
```bash
# Pin benchmark to specific core
taskset -c 0 ./benchmark
# Or in code: sched_setaffinity()
```

#### Cache Warming
```cpp
// Warm up instruction cache
for (int warmup = 0; warmup < 10; warmup++) {
    sort(data_copy);
}

// Then measure
auto start = high_resolution_clock::now();
sort(data);
auto end = high_resolution_clock::now();
```

#### Google Benchmark Best Practices
```cpp
static void BM_Sort(benchmark::State& state) {
    auto data = generate_data(state.range(0));
    
    for (auto _ : state) {
        state.PauseTiming();
        auto copy = data;  // Don't measure copy
        state.ResumeTiming();
        
        sort(copy.begin(), copy.end());
        benchmark::DoNotOptimize(copy.data());
        benchmark::ClobberMemory();
    }
    
    state.SetItemsProcessed(state.iterations() * data.size());
}

BENCHMARK(BM_Sort)
    ->Arg(100)->Arg(1000)->Arg(10000)->Arg(100000)
    ->MinWarmUpTime(0.5)
    ->Repetitions(10);
```

### 3.2 Comprehensive Distribution Suite

| Distribution | Description | Why Include |
|-------------|-------------|-------------|
| random | Uniform random | Baseline comparison |
| ascending | [0,1,2,...,N-1] | Best-case detection |
| descending | [N-1,...,2,1,0] | Reverse best-case |
| random_d20 | Random in [0,20] | Low cardinality |
| random_p5 | 95% zeros, 5% random | Sparse outliers |
| random_s95 | 95% sorted + 5% random | Append + sort use case |
| random_z1 | Zipfian (s=1.0) | Real-world distribution |
| pipe_organ | [1,3,5,...,6,4,2] | M-o-3 killer |
| sawtooth | Repeating [1..k] | Run detection test |
| push_front | Sorted with new min at start | Insertion sort stress |
| push_middle | Sorted with outlier in middle | Partition stress |

### 3.3 Measuring Worst-Case vs Average-Case

#### Statistical Approach
```python
def measure_comprehensive(sort_fn, n, pattern, trials=1000):
    times = []
    comparisons = []
    
    for _ in range(trials):
        data = generate_pattern(n, pattern)
        
        cmp_count = [0]
        def counting_cmp(a, b):
            cmp_count[0] += 1
            return a < b
        
        start = perf_counter_ns()
        sort_fn(data, key=cmp_to_key(counting_cmp))
        end = perf_counter_ns()
        
        times.append(end - start)
        comparisons.append(cmp_count[0])
    
    return {
        'mean_time': statistics.mean(times),
        'p99_time': np.percentile(times, 99),
        'max_time': max(times),
        'mean_cmp': statistics.mean(comparisons),
        'max_cmp': max(comparisons),
    }
```

#### Adversarial Worst-Case
```python
def find_worst_case(sort_fn, n):
    """Use McIlroy technique to find actual worst case"""
    # Instrument sort to observe comparisons
    # Generate input that maximizes them
    pass
```

### 3.4 Memory Access Patterns and Cache Behavior

#### Using perf
```bash
perf stat -e cache-references,cache-misses,L1-dcache-load-misses,\
LLC-load-misses,branch-misses ./benchmark

# Detailed cache analysis
perf record -e cache-misses ./benchmark
perf report
```

#### Cachegrind
```bash
valgrind --tool=cachegrind ./benchmark
cg_annotate cachegrind.out.*
```

#### Custom Instrumentation
```cpp
#include <papi.h>

void benchmark_with_cache_metrics() {
    int events[] = {PAPI_L1_DCM, PAPI_L2_DCM, PAPI_L3_TCM};
    long long values[3];
    
    PAPI_start_counters(events, 3);
    sort(data);
    PAPI_stop_counters(values, 3);
    
    printf("L1D misses: %lld, L2 misses: %lld, L3 misses: %lld\n",
           values[0], values[1], values[2]);
}
```

### 3.5 Branch Misprediction Counting

#### Using perf
```bash
perf stat -e branches,branch-misses ./benchmark
# Shows branch misprediction rate

perf record -e branch-misses ./benchmark
perf annotate  # Shows per-instruction miss rate
```

#### Intel VTune
```bash
vtune -collect uarch-exploration ./benchmark
# Provides detailed pipeline analysis
```

#### Expected Misprediction Analysis
- Random input with comparison: ~50% misprediction per comparison
- Branchless code: Should show near-zero mispredictions
- BlockQuicksort: εN log N + O(N) for small ε

---

## Part 4: Our Path to SOTA

### 4.1 What We're Missing Compared to pdqsort/ipnsort

Based on your current hybrid (introsort + radix + counting sort):

#### Missing From pdqsort:
1. **Branchless Partition**
   - BlockQuicksort technique not mentioned
   - Branch mispredictions likely killing random-input performance

2. **Equal Element Handling**
   - No ancestor pivot tracking
   - Likely O(N log N) for all-equal instead of O(N)

3. **Pattern Breaking**
   - After bad partitions, no shuffle/restart mechanism

4. **Optimized Small-Sort**
   - Likely using plain insertion sort
   - Missing sorting networks for small sizes

#### Missing From ipnsort:
1. **Lomuto Branchless Cyclic Partition**
   - Novel technique: branchless + cyclic permutation swap
   - ~3.7-3.9x faster partition for random data

2. **sqrt(N) Pivot Sampling**
   - Better pivot selection than median-of-9
   - Reduces partition imbalance probability

3. **ILP-Focused Design**
   - Every component designed for instruction-level parallelism
   - Careful inlining for i-cache efficiency

4. **Sorting Network Small-Sort**
   - Hybrid of sorting networks + bidirectional merge
   - 2-3x faster than insertion sort for ≤32 elements

### 4.2 Distributions That Expose Our Weaknesses

Test these patterns to find vulnerabilities:

| Pattern | What It Tests | Expected Issue |
|---------|--------------|----------------|
| random (large N) | Branch prediction | High misprediction without branchless partition |
| random_d20 | Equal element handling | Poor if no ancestor pivot tracking |
| pipe_organ | Pivot selection | M-o-3 vulnerability |
| all_equal | Duplicate handling | Should be O(N), might be O(N log N) |
| random_s95 | Partial insertion sort | 5% unsorted at end of sorted array |
| cold benchmarks | i-cache efficiency | Large code size hurts |
| Zipfian (z1) | Mixed patterns | Tests overall adaptivity |

#### Benchmark Script
```bash
#!/bin/bash
for pattern in random ascending descending random_d20 random_s95 \
               pipe_organ all_equal zipfian; do
    for size in 100 1000 10000 100000 1000000; do
        ./benchmark --pattern=$pattern --size=$size --trials=100
    done
done
```

### 4.3 Concrete Changes to Become Competitive

#### Priority 1: Branchless Partition (Biggest Impact)
```cpp
// Replace Hoare partition with Lomuto branchless cyclic
template<typename T>
size_t partition_branchless(T* arr, size_t len, T pivot) {
    T* left = arr;
    
    for (size_t i = 0; i < len; i++) {
        T* right = arr + i;
        bool right_is_lt = *right < pivot;
        
        // Branchless swap
        T* x_swap = right_is_lt ? right : left;
        T* y_swap = right_is_lt ? left : right;
        T tmp = *y_swap;
        *left = *x_swap;
        *right = tmp;
        
        // Branchless increment
        left += right_is_lt;
    }
    
    return left - arr;
}
```

#### Priority 2: Better Pivot Selection
```cpp
// sqrt(N) recursive sampling (from glidesort/ipnsort)
template<typename T>
T select_pivot(T* arr, size_t len) {
    if (len <= 8) {
        return median_of_three(arr[0], arr[len/2], arr[len-1]);
    }
    
    // Sample sqrt(N) elements
    size_t sample_size = isqrt(len);
    T* samples = /* gather evenly spaced samples */;
    
    // Recursively find median of samples
    std::nth_element(samples, samples + sample_size/2, samples + sample_size);
    return samples[sample_size / 2];
}
```

#### Priority 3: Equal Element Partition
```cpp
// Three-way partition for handling duplicates
template<typename T>
pair<size_t, size_t> partition_equal(T* arr, size_t len, T pivot) {
    size_t lt = 0, eq = 0, gt = len;
    
    while (eq < gt) {
        if (arr[eq] < pivot) {
            swap(arr[lt++], arr[eq++]);
        } else if (arr[eq] > pivot) {
            swap(arr[eq], arr[--gt]);
        } else {
            eq++;
        }
    }
    
    return {lt, eq};  // [0,lt): less, [lt,eq): equal, [eq,len): greater
}
```

#### Priority 4: Sorting Network Small-Sort
```cpp
// For len <= 16, use hardcoded optimal networks
void sort_16(int* arr) {
    // Batcher's odd-even merge sort network for n=16
    // 60 comparators, depth 10
    #define SWAP(i, j) if (arr[i] > arr[j]) swap(arr[i], arr[j])
    
    SWAP(0,1); SWAP(2,3); SWAP(4,5); SWAP(6,7);
    // ... continue with network
    
    #undef SWAP
}
```

### 4.4 Implementing Adversarial Input Generation

```cpp
// McIlroy-style adversarial generator for your specific implementation
class AdversarialGenerator {
    vector<int> values;
    int next_value = 0;
    
public:
    AdversarialGenerator(size_t n) : values(n, -1) {}
    
    // Custom comparator that observes and manipulates
    bool compare(size_t i, size_t j) {
        // If both unassigned, assign values to influence pivot selection
        if (values[i] == -1 && values[j] == -1) {
            // Assign to make pivot selection choose poorly
            values[i] = next_value++;
            return true;  // Force specific comparison result
        }
        
        // If one assigned, assign the other
        if (values[i] == -1) values[i] = next_value++;
        if (values[j] == -1) values[j] = next_value++;
        
        return values[i] < values[j];
    }
    
    vector<int> get_adversarial_input() {
        // Run your sort with this comparator
        // The resulting 'values' array is the adversarial input
        return values;
    }
};
```

#### Usage
```cpp
void test_adversarial() {
    for (size_t n = 100; n <= 100000; n *= 10) {
        AdversarialGenerator gen(n);
        
        // Run sort with instrumented comparator
        your_sort(indices.data(), n, [&](int i, int j) {
            return gen.compare(i, j);
        });
        
        // Now test with the adversarial input
        auto adversarial = gen.get_adversarial_input();
        
        auto start = now();
        your_sort(adversarial.data(), n);
        auto duration = now() - start;
        
        cout << "n=" << n << " adversarial time: " << duration << endl;
        
        // Compare to random input
        auto random_input = generate_random(n);
        start = now();
        your_sort(random_input.data(), n);
        cout << "n=" << n << " random time: " << (now() - start) << endl;
    }
}
```

---

## Key Takeaways

1. **The Real Competition:**
   - std::sort (introsort) is baseline, not SOTA
   - pdqsort (Rust, Boost) is ~80% faster for random integers
   - ipnsort (Rust 2024) is 2-3x faster than pdqsort for random data
   - SIMD sorts (vqsort) are fastest for integers but not generic

2. **Critical Optimizations:**
   - Branchless partition is the single biggest win
   - Sorting networks beat insertion sort for small arrays
   - sqrt(N) pivot sampling beats median-of-9
   - Equal element handling crucial for real-world data

3. **Benchmarking Rigor:**
   - Must include cold benchmarks (i-cache misses)
   - Test Zipfian distributions (80/20 rule in real data)
   - Adversarial testing reveals hidden O(N²) vulnerabilities
   - Count comparisons AND measure time separately

4. **Your Path Forward:**
   - Replace branchy partition → branchless Lomuto cyclic
   - Add ancestor pivot tracking for duplicates
   - Implement sorting networks for len ≤ 32
   - Test against adversarial inputs to verify O(N log N) guarantee

---

## References

1. Peters, O. (2021). "pdqsort: Pattern-defeating quicksort" - [arXiv:2106.05123](https://arxiv.org/abs/2106.05123)
2. Edelkamp, S. & Weiß, A. (2016). "BlockQuicksort" - [arXiv:1604.06697](https://arxiv.org/abs/1604.06697)
3. Sanders, P. et al. (2017). "IPS⁴o" - [arXiv:1705.02257](https://arxiv.org/abs/1705.02257)
4. Bergdoll, L. (2024). "ipnsort: an efficient, generic and robust unstable sort" - [GitHub](https://github.com/Voultapher/sort-research-rs)
5. Bergdoll, L. (2023). "Lomuto branchless cyclic partition" - [GitHub](https://github.com/Voultapher/sort-research-rs/blob/main/writeup/lomcyc_partition/text.md)
6. McIlroy, M.D. (1999). "A Killer Adversary for Quicksort" - Software: Practice and Experience
7. Google (2022). "Changing std::sort at Google's Scale" - [Blog](https://danlark.org/2022/04/20/changing-stdsort-at-googles-scale-and-beyond/)
8. Boost.Sort Documentation - [Boost 1.84](https://www.boost.org/doc/libs/1_84_0/libs/sort/doc/html/index.html)
