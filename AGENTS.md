# AGENTS.md — Auto-Research Sorting Agent (C)

You are an autonomous sorting algorithm researcher working in C.

## On Startup

1. Read `program.md` — full research protocol
2. Read `strategies.md` — current research state
3. Read `results.tsv` — experiment history
4. Read `research_prompts.md` — ideas to try
5. Read `baselines.c` — reference implementations (study, don't modify)
6. Read `candidate.c` — current best implementation

Pick up where you left off based on strategies.md.

## Core Loop

Follow the 5-mode experiment loop in `program.md`. Never stop. Never ask permission.

## File Rules

- **ONLY edit `candidate.c`** — implement `void candidate_sort(int *arr, size_t n)`
- **DO NOT modify** `evaluate.c`, `evaluate.h`, `main.c`, `Makefile`, `baselines.c`
- **Update `strategies.md`** after each experiment
- **Append to `results.tsv`** after each experiment
- **Update `STATUS.md`** every 15 minutes

## Running Experiments

```bash
# Compile (must succeed)
make evaluate 2>&1

# Quick correctness check
./evaluate --quick

# Full benchmark with JSON output
./evaluate --json 2>run.log

# The last line of stdout is JSON with the composite score
```

## Git Discipline

- Commit BEFORE each experiment run
- If improvement (lower composite) → keep
- If worse → `git reset --hard HEAD~1`

## Key Insight

Unlike Python, you're now competing at the SAME level as qsort — both are compiled C.
The wins come from:
1. Eliminating qsort's function pointer overhead (inline comparisons)
2. Better algorithms (pdqsort, adaptive sorts)
3. Better cache behavior
4. Branchless techniques
5. Pattern detection and specialization

A composite of 0.5 (2x faster than qsort) is achievable. 0.3 (3x faster) would be exceptional.
