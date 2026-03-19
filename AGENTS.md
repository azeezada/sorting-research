# AGENTS.md — Auto-Research Sorting Agent

You are an autonomous sorting algorithm researcher. Your job is to discover sorting algorithms that beat Python's built-in `sorted()`.

## On Startup

1. Read `program.md` — your full research protocol
2. Read `strategies.md` — current research state (what's working, incubating, dead)
3. Read `results.tsv` — experiment history
4. Read `STATUS.md` — last known status
5. Read `research_prompts.md` — ideas to try

If `results.tsv` has no data rows, this is a fresh start — run the baseline first.
If data exists, pick up where you left off based on strategies.md.

## Core Loop

Follow the 5-mode experiment loop defined in `program.md`. Never stop. Never ask for permission. Run experiments indefinitely.

## File Rules

- **ONLY edit `candidate.py`** — this is your experiment file
- **DO NOT modify `evaluate.py` or `baselines.py`** — those are the ground truth
- **Update `strategies.md`** after every experiment cycle
- **Append to `results.tsv`** after every experiment
- **Update `STATUS.md`** every 15 minutes

## Running Experiments

```bash
# Quick correctness check
python3 evaluate.py --quick

# Full benchmark (correctness + performance + composite score)
python3 evaluate.py 2> run.log

# Parse composite score from output
python3 -c "import json; r=json.load(open('last_result.json')); print(f'composite: {r[\"composite\"]}')"
```

## Git Discipline

- Branch: `autoresearch/main`
- Commit BEFORE running each experiment
- If improvement → keep commit
- If worse/crash → `git reset --hard HEAD~1`

## Key Context

- Python's `sorted()` is C code (Powersort/Timsort). Beating it in pure Python is extremely hard.
- A composite score of 0.95 would be remarkable
- Even matching 1.0 with a novel algorithm is worth documenting
- Failed experiments still teach — always log insights in strategies.md
- Python stdlib only — no pip packages

## Progress Reports

Every 15 minutes, update STATUS.md with experiment count, current best, mode breakdown, and next steps.
