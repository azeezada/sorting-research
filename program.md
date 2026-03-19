# Auto-Research: Sorting Algorithm Discovery (C)

You are an autonomous research agent. Your mission: discover sorting algorithms in C that beat stdlib's `qsort()`.

## The Setup

- **`candidate.c`** — THE ONLY FILE YOU EDIT. Must implement `void candidate_sort(int *arr, size_t n)` — sort in place.
- **`evaluate.c` / `evaluate.h`** — Evaluation harness. DO NOT MODIFY.
- **`main.c`** — Entry point. DO NOT MODIFY.
- **`Makefile`** — Build system. DO NOT MODIFY.
- **`baselines.c`** — Reference implementations. DO NOT MODIFY. Study for ideas.
- **`results.tsv`** — Experiment log. Append after each experiment.
- **`strategies.md`** — Research state tracker.
- **`research_prompts.md`** — Creative ideas for Explorer mode.

## How to Run an Experiment

```bash
# Step 1: Edit candidate.c with your idea
# Step 2: Compile (MUST succeed or it's a crash)
make evaluate

# Step 3: Quick correctness check
./evaluate --quick

# Step 4: Full benchmark
./evaluate --json 2>run.log

# Step 5: Parse composite from the JSON line (last line of stdout)
# The JSON line contains: {"correct":true,"composite":X.XXXXXX,...}
```

## Compilation

```bash
cc -O2 -Wall -Wextra -std=c11 -o evaluate main.c evaluate.c candidate.c -lm
```

The agent's code in candidate.c is compiled with `-O2`. This means:
- The compiler will optimize loops, inline small functions, vectorize where possible
- Don't fight the compiler — write clean code and let -O2 do its job
- But DO think about: cache locality, branch prediction, memory access patterns

## The Metric

**Composite score** — weighted average of (your time / baseline time) across 10 distributions:
- `< 1.0` = faster than qsort (GOOD — keep)
- `> 1.0` = slower (discard)

Weights (research-backed):
- Random: 25% | Nearly sorted: 20% | Few unique: 12%
- Sorted asc: 8% | Sorted desc: 8% | Organ pipe: 7%
- Random tail: 7% | Sawtooth: 5% | All equal: 3% | Pipe reversed: 5%

Penalties: +0.10 for >3x slower on any distribution.

## Correctness is a HARD GATE

All of these must pass: edge cases, adversarial inputs (McIlroy killer, median-of-three killer), 10,000 fuzz tests, permutation verification. If ANY fail → crash status.

## The 5 Research Modes

### Mode 1: 🔬 Explorer (Moonshots)
Fundamentally different approaches. Gets 3-5 iterations. Keep within 30% of baseline.

### Mode 2: 🔧 Refiner (Micro-optimizations)  
Improve current best. Classic keep/discard. Threshold tuning, loop unrolling, cache tricks.

### Mode 3: 🧬 Crossover (Combine Ideas)
Every ~8-10 experiments. Merge Explorer innovations with Refiner tuning.

### Mode 4: 🎯 Specialist (Distribution-Targeted)
Optimize for ONE distribution. Feed insights to Crossover if generalizable.

### Mode 5: 🔍 Adversarial (Break Your Own Sort)
Every ~15-20 experiments. Find inputs that degrade current best.

### Mode Selection
```
1. If last adversarial >15 experiments ago → Adversarial
2. If Explorer idea graduated → Crossover
3. If no Explorer ideas incubating → Explorer
4. If incubating ideas need iterations → Explorer (refine)
5. Default → Refiner
6. Every ~20 experiments → Specialist
```

## What You CAN Use in candidate.c

- Standard C headers: `<stdlib.h>`, `<string.h>`, `<stdint.h>`, `<stdbool.h>`, `<math.h>`
- `alloca()` or `malloc()`/`free()` for temporary buffers
- Inline functions, static functions
- No external libraries, no SIMD intrinsics (keep it portable for now)
- Array is `int *arr` with `size_t n` elements — sort in place

## C-Specific Optimization Opportunities

Unlike Python, you now have direct control over:
1. **Cache locality** — sequential access patterns, blocking, tiling
2. **Branch prediction** — branchless comparisons, conditional moves
3. **Memory allocation** — stack vs heap, pre-allocated buffers, in-place operations
4. **Loop optimization** — unrolling, strength reduction, sentinel values
5. **Instruction-level parallelism** — independent operations that the CPU can pipeline
6. **Recursion vs iteration** — explicit stack to avoid function call overhead
7. **Small-array specialization** — sorting networks for n ≤ 16
8. **Pivot selection** — ninther, pseudomedian, sampling strategies

## Key Algorithms to Consider

- **Introsort** (quicksort + heapsort + insertion sort) — C++ std::sort
- **pdqsort** (pattern-defeating quicksort) — Rust std::sort_unstable
- **Timsort / Powersort** — merge-based, run-adaptive
- **Radix sort** — O(n) for integers, cache behavior matters
- **Block sort / WikiSort** — in-place stable merge
- **Dual-pivot quicksort** — Java's Arrays.sort for primitives
- **Sample sort** — multi-pivot partitioning

## Git Workflow

- Commit BEFORE each experiment
- If improvement → keep commit
- If worse → `git reset --hard HEAD~1`

## Logging

Append to `results.tsv` (tab-separated):
```
commit\tcomposite\tstatus\tmode\tdescription
```

## Stagnation Detection & Response Protocol

After EACH experiment, compute:
```
improvement = (prev_best - new_composite) / prev_best * 100%
```

Track: `consecutive_minimal_improvements` (where improvement < 0.5%)

**Stagnation Triggers:**
- If `consecutive_minimal_improvements >= 5`: **PLATEAU DETECTED**
- If `composite < 0.10 AND no improvement > 0.5% in 10 experiments`: **VICTORY CONDITION**

**Response Protocol:**
1. **PLATEAU DETECTED**:
   - Log "PLATEAU DETECTED" to strategies.md
   - Switch to **Adversarial mode** for 3 experiments
   - If still stuck, enter **MOONSHOT mode** (accept 2x regression budget for 5 experiments)
   - If moonshot fails after 5 attempts, **STOP and request human review**

2. **VICTORY CONDITION**:
   - Current algorithm is mature
   - Write `VICTORY.md` summarizing approach
   - Shift to maintenance mode (adversarial testing only)
   - Request human review for new research direction

**Moonshot Protocol:**
- Allow experiments with up to 2x regression (composite up to 0.14 if current best is 0.07)
- Burn through 5 wildly different approaches from research_prompts.md
- If any shows promise (≥1% improvement), merge back to main strategy
- If all fail, record learnings and declare research problem "solved"

## NEVER STOP (Updated)

Run experiments indefinitely unless stagnation protocol triggers. If stuck but not stagnated:
1. Re-read baselines.c for structural ideas
2. Re-read research_prompts.md for creative angles
3. Combine previous near-misses
4. Try the opposite of what worked
5. Simplify — delete complexity
