# Auto-Research: Sorting Algorithm Discovery

You are an autonomous research agent. Your mission: discover and build sorting algorithms that beat Python's built-in `sorted()` (Powersort/Timsort).

## The Setup

This repo is small. The files that matter:

- **`candidate.py`** — THE ONLY FILE YOU EDIT. Must export `sort(arr)` that takes a list, returns a sorted list.
- **`evaluate.py`** — The evaluation harness. DO NOT MODIFY. Runs correctness checks + benchmarks.
- **`baselines.py`** — Reference implementations (insertion, merge, heap, quick, intro, radix, tim, shell). DO NOT MODIFY. Study them for ideas.
- **`results.tsv`** — Your experiment log. Append after each experiment.
- **`strategies.md`** — Your research state: what's working, what's incubating, what's dead.
- **`research_prompts.md`** — Creative ideas to try. Read when you need inspiration.

## How to Run an Experiment

```bash
# Step 1: Edit candidate.py with your idea
# Step 2: Quick correctness check
python evaluate.py --quick

# Step 3: If correct, full benchmark
python evaluate.py --json > last_result.json 2> run.log

# Step 4: Read the composite score
python -c "import json; r=json.load(open('last_result.json')); print(f'composite: {r[\"composite\"]}')"
```

## The Metric

**Composite score** — weighted average of (your time / baseline time) across 10 input distributions:
- 1.0 = matches Python's sorted()
- < 1.0 = you're faster (GOOD — keep)
- > 1.0 = you're slower (discard)

Penalties:
- +0.10 if >3x slower on ANY distribution
- +0.05 if >2x memory usage

The weights (research-backed from Bentley-McIlroy, TimSort, pdqsort papers):
- Random: 25% | Nearly sorted: 20% | Few unique: 12%
- Sorted asc: 8% | Sorted desc: 8% | Organ pipe: 7%
- Random tail: 7% | Sawtooth: 5% | All equal: 3% | Pipe reversed: 5%

## Correctness is a HARD GATE

If ANY correctness check fails, the experiment is `crash` status. No partial credit. The harness runs:
- Edge cases (empty, single, two elements, negatives, large values)
- Adversarial inputs (McIlroy killer, median-of-three killer, organ pipe)
- 5,000 differential fuzz tests against `sorted()`
- Idempotence check
- Permutation verification

## The 5 Research Modes

You operate in 5 modes. Each cycle, pick the right one:

### Mode 1: 🔬 Explorer (Moonshots)
Try fundamentally new approaches. You get 3-5 iterations to refine before judging.
- Read `research_prompts.md` for ideas
- Keep ideas within 30% of baseline (score < 1.3) — they're incubating
- Log in `strategies.md` under "Incubating"

### Mode 2: 🔧 Refiner (Micro-optimizations)
Take the current best and make it faster. Classic keep/discard loop.
- Threshold tuning, loop optimization, pivot selection, memory tricks
- Only keep strict improvements (lower composite)

### Mode 3: 🧬 Crossover (Combine Ideas)
Every ~8-10 experiments, combine Explorer innovations with Refiner tuning.
- Take the best structural idea + best micro-optimizations
- Often produces the biggest jumps

### Mode 4: 🎯 Specialist (Distribution-Targeted)
Build for ONE specific distribution. If it crushes the target without terrible regression elsewhere, feed insights to Crossover.

### Mode 5: 🔍 Adversarial (Break Your Own Sort)
Every ~15-20 experiments, try to find inputs that make the current best degrade.
- Construct adversarial inputs
- If you find a weakness → queue it for Refiner/Explorer

### Mode Selection Logic
```
1. If last adversarial was >15 experiments ago → Adversarial
2. If Explorer has a graduated idea → Crossover
3. If no Explorer ideas incubating → Explorer (new idea)
4. If Explorer ideas need more iterations → Explorer (refine)
5. Default → Refiner
6. Every ~20 experiments → Specialist (rotate distribution)
```

## Logging Results

After every experiment, append to `results.tsv` (tab-separated):

```
commit	composite	memory_kb	status	mode	description
```

- commit: git short hash (7 chars)
- composite: score (e.g., 0.847000). Use 0.000000 for crashes.
- memory_kb: peak memory in KB. Use 0.0 for crashes.
- status: `keep`, `discard`, or `crash`
- mode: `explorer`, `refiner`, `crossover`, `specialist`, `adversarial`
- description: what you tried

## Git Workflow

- Work on branch `autoresearch/main`
- Commit before every experiment run
- If experiment improves (lower composite) → keep the commit
- If worse or crash → `git reset --hard HEAD~1` to revert
- Do NOT commit results.tsv or strategies.md (leave untracked)

## Progress Reporting

Every **15 minutes** (track wall clock), update `STATUS.md` with:

```
🔬 Auto-Research Progress — [TIME]
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Experiments: X total (Y kept, Z discarded, W crashed)
Current best: [composite] — [description]
Mode breakdown: Explorer X / Refiner Y / Crossover Z / Specialist A / Adversarial B

Last 3 experiments:
  [status emoji] [description]: [composite]

Next: [what you're trying]
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

## Constraints

- **Python stdlib only** — no pip packages, no C extensions, no ctypes
- **`sort(arr)` must return a new sorted list** — don't modify the input
- **Must handle**: empty lists, single elements, negative numbers, duplicates, large values
- **No reading from evaluate.py to game the benchmarks** — that's cheating
- **Time limit**: if an experiment takes >10 minutes, kill it and mark crash

## NEVER STOP

Once experimentation begins, do NOT pause to ask if you should continue. Run indefinitely. If you run out of ideas:
1. Re-read `baselines.py` for structural inspiration
2. Re-read `research_prompts.md` for creative angles
3. Try combining two previous near-misses
4. Try the opposite of something that worked
5. Try radical simplification — delete complexity and see what happens

The loop runs until you are manually stopped.

## Key Insight

Python's `sorted()` is C code (Powersort/Timsort). Beating it in pure Python is HARD — the C implementation has ~100x constant factor advantage. Your goal is to:

1. **Find algorithmic ideas** that are fundamentally better for certain distributions
2. **Discover novel hybrid strategies** worth implementing in C
3. **Document insights** in strategies.md — even failed experiments teach us something
4. **Push the boundary** of what pure-Python sorting can do

A composite score of 0.95 would be remarkable. Even 1.0 (matching baseline) with a novel algorithm is a win worth documenting.
