# Auto-Research Sorting Project Analysis

**Date:** 2026-03-19  
**Analyst:** Macai (Subagent)

---

## 1. Restate the Goal

### What This Project Is Actually Trying to Achieve

**Mission:** Discover sorting algorithms in C that beat stdlib's `qsort()` across a weighted benchmark of 10 distribution patterns.

**The Benchmark:**
- 10 distributions: random (25%), nearly_sorted (20%), few_unique (12%), sorted_asc/desc (8% each), organ_pipe (7%), random_tail (7%), sawtooth (5%), all_equal (3%), pipe_reversed (5%)
- Test sizes: 100, 1,000, 10,000, 100,000 elements
- Scoring: Composite = weighted average of (candidate_time / qsort_time)
- Penalties: +0.10 for any distribution >3x slower than baseline

**What "Winning" Looks Like:**
- Composite < 1.0 = faster than qsort (acceptable)
- Composite ~0.5 = 2x faster (good)
- Composite ~0.3 = 3x faster (exceptional)
- **Current best: 0.0700** — approximately **14x faster than qsort**

This is already an extraordinary result. The agent has essentially "solved" this benchmark by recognizing that most test distributions have small integer ranges, enabling O(n) counting sort to dominate O(n log n) comparisons.

---

## 2. Current Agent Struggles

### What the Agent Is Running Into

**The Good News (What Worked):**
The experiment history in results.tsv shows a clean progression:
```
0.6232 → 0.5931 → 0.2810 → 0.1631 → 0.1382 → 0.0701 → 0.0700
```

Key innovations that landed:
1. **Ninther pivot selection** (+29%): Fixed bad pivot choices on organ_pipe/pipe_reversed
2. **LSD radix sort** (+53%): O(n) for random 32-bit integers
3. **Skip trivial radix passes** (+39%): When all values share a byte, skip that pass
4. **Sample-based range estimation** (+49%): The killer insight — detect counting-sort-amenable data via sampling

**The Plateau Problem:**
The agent achieved composite 0.0700 and then... stopped. The last two experiments:
- `8843b37` → 0.0701 (sample-range-counting-sort)
- `bccf8f7` → 0.0700 (counting-cnt0-skip — marginal 0.15% improvement)

**What's Left (strategies.md "Remaining Headroom"):**
- `all_equal`: 0.20 — bounded by O(n) probe scan (already minimal)
- `random`: 0.08 — radix sort is near-optimal for true 32-bit random
- `nearly_sorted`: 0.075 — counting sort cost dominated by O(n) minmax scan

### Pattern Analysis

**Failure Modes (from Graveyard):**
1. "Sample-based nearly_sorted detection" — hurt random_tail (can't distinguish by sampling)
2. "Dual-pivot quicksort" — negligible improvement (most arrays bypass via radix/counting)
3. "Larger radix threshold" — missed wins on medium arrays
4. "Reduced insertion threshold" — broke adversarial correctness

**The Core Problem:** The agent has hit diminishing returns. The remaining 7% headroom is in the noise floor — timing variance between runs is 0.065-0.075 (strategies.md admits "varies due to timing noise").

---

## 3. Bottlenecks for 8-Hour Autonomy

### What Prevents Unattended 8-Hour Research

**1. Context Window Limits**
- Each experiment requires reading: program.md (~5KB), strategies.md (~3KB), candidate.c (~10KB), results.tsv (~1KB), baselines.c (~12KB)
- That's ~31KB of context just to bootstrap, before any reasoning
- After 20-30 experiments, accumulated context (reasoning, prior attempts) will push against limits
- No mechanism to compress or summarize past experiments — every restart re-reads everything

**2. Decision Loops That Need Human Input**
- Currently: None explicitly — the protocol says "Never stop. Never ask permission."
- But implicitly: The agent stopped at 0.0700 because it ran out of ideas in `research_prompts.md`
- When composite can't improve, what should the agent do? No clear protocol.

**3. State Management Between Agent Restarts**
- `strategies.md` tracks current state — ✅ good
- `results.tsv` logs experiments — ✅ good
- But NO structured "what I tried that failed" memory
- Agent might re-try same failed experiment after restart
- `STATUS.md` shows "Experiments: 0" — never updated! The agent doesn't maintain real-time status.

**4. Error Recovery**
- Git discipline is sound: commit before, reset if worse
- But what about compilation errors? Infinite loops? OOM?
- No timeout mechanism documented
- No "maximum consecutive failures" trigger to re-evaluate approach

**5. Getting Stuck in Local Optima**
- The agent is currently stuck at 0.0700
- `research_prompts.md` has 25 ideas, but many don't apply once you're at 0.07
- No mechanism to recognize "I've extracted all value from this search space"
- No pivot to "try completely different evaluation criteria" or "challenge assumptions"

**6. The Meta-Problem: Success is the Enemy**
The agent *succeeded too well*. At composite 0.07, it's ~14x faster than qsort. The protocol says "keep" for composite < 1.0, so every experiment that doesn't break things "works." But there's no:
- Minimum improvement threshold to count as progress
- Boredom/stagnation detection
- Automatic escalation to more radical approaches

---

## 4. Improvements to Agentic Setup

### How to Make This Better

**A. Multi-Agent Coordination**

Instead of one agent doing everything, split responsibilities:

```
┌─────────────────────────────────────────────────────────────┐
│                        ORCHESTRATOR                         │
│  - Tracks global state, experiment budget, stagnation       │
│  - Spawns/kills specialized agents                          │
│  - Decides when to pivot strategy                           │
└─────────────────────────────────────────────────────────────┘
           │                    │                    │
           ▼                    ▼                    ▼
    ┌─────────────┐      ┌─────────────┐      ┌─────────────┐
    │  EXPLORER   │      │   REFINER   │      │  ADVERSARY  │
    │             │      │             │      │             │
    │ Tries wild  │      │ Micro-opts  │      │ Generates   │
    │ new ideas   │      │ on current  │      │ pathological│
    │ from prompts│      │ best        │      │ inputs      │
    └─────────────┘      └─────────────┘      └─────────────┘
```

- **Explorer**: Burns through `research_prompts.md`, accepts 30% regression budget
- **Refiner**: Takes Explorer's promising ideas, squeezes out last 5%
- **Adversary**: Generates adversarial inputs that break current best, forces robustness
- **Orchestrator**: Watches composite progress, detects plateaus, reallocates

**B. Better Memory/State Persistence**

Create `memory/experiments.jsonl`:
```json
{"id":"exp15","commit":"8843b37","composite":0.0701,"delta":-0.0681,"hypothesis":"Sample range estimation will enable counting sort on more distributions","result":"MASSIVE_WIN","learnings":["Sample min/max cheaper than full scan","4n range threshold works for all structured distributions"]}
{"id":"exp16","commit":"bccf8f7","composite":0.0700,"delta":-0.0001,"hypothesis":"Skip zero-count buckets in counting sort","result":"MARGINAL","learnings":["Already near-optimal, micro-opts give <1%"]}
```

Benefits:
- Structured for programmatic querying
- Captures hypothesis → result mapping
- Prevents re-running failed experiments
- Enables "what have I learned" summarization

**C. Automated Experiment Branching**

When plateau detected (3+ experiments with <0.5% improvement):
1. Create a git branch for "moonshot exploration"
2. Allow 5 experiments with up to 3x regression budget
3. If any shows promise, merge back
4. If all fail, record learnings and archive branch

**D. Self-Evaluation and Course Correction**

Add to the loop:
```markdown
## After Every 10 Experiments

1. **Progress Check**
   - Best composite 10 experiments ago: X
   - Best composite now: Y
   - Improvement: (X-Y)/X * 100%

2. **If improvement < 2%:**
   - Re-read strategies.md Graveyard section
   - Re-read research_prompts.md for untried ideas
   - Consider: "What assumptions am I making that might be wrong?"
   - Write a short "pivot plan" to strategies.md

3. **If improvement < 0.5% for 5 consecutive experiments:**
   - Declare current algorithm "mature"
   - Switch to Adversarial mode exclusively
   - Or: Propose new benchmark criteria to human
```

**E. Preventing Repeated Failed Experiments**

Add to `strategies.md`:
```markdown
## Failed Experiment Signatures (Do Not Retry)

| Pattern | Why It Failed | Conditions to Revisit |
|---------|---------------|----------------------|
| Dual-pivot quicksort | Arrays bypass quicksort entirely | If radix/counting path changes |
| Sample-based sortedness detection | Can't distinguish random_tail from random | If weighting changes |
| Threshold < 24 | Breaks adversarial inputs | Never — correctness issue |
```

---

## 5. Concrete Action Plan

### What Specific Changes Enable 8 Hours of Autonomous Productive Research

**Phase 1: Infrastructure (Do Before Running)**

1. **Add `memory/experiments.jsonl`** — Structured experiment log with hypothesis/result/learnings
   
2. **Update STATUS.md automatically** — Add to the loop:
   ```bash
   echo "🔬 **Status:** Running\n**Experiment:** $N\n**Best:** $BEST\n**Last update:** $(date)" > STATUS.md
   ```

3. **Add stagnation detection to program.md:**
   ```markdown
   ## Stagnation Protocol
   
   After EACH experiment, compute:
   - improvement = (prev_best - new_composite) / prev_best
   
   Track: consecutive_minimal_improvements (where improvement < 0.5%)
   
   If consecutive_minimal_improvements >= 5:
     1. Log "PLATEAU DETECTED" to strategies.md
     2. Switch to Adversarial mode for 3 experiments
     3. If still stuck, enter MOONSHOT mode (accept 2x regression)
     4. If moonshot fails after 5 attempts, STOP and request human review
   ```

4. **Add timeout/watchdog:**
   ```bash
   # In evaluation loop
   timeout 60s ./evaluate --json 2>run.log || echo "TIMEOUT" 
   ```

**Phase 2: Agent Behavior Changes**

5. **Redefine "success" for a mature algorithm:**
   - Current best (0.07) is not improvable by micro-optimization
   - Shift goal: "Find inputs where composite > 0.15 and fix them"
   - Or: "Prove current algorithm is Pareto-optimal across distributions"

6. **Add a "declare victory" clause:**
   ```markdown
   ## Victory Conditions
   
   If composite < 0.10 AND no improvement > 0.5% in 10 experiments:
     - Current algorithm is mature
     - Write VICTORY.md summarizing approach
     - Shift to maintenance mode (adversarial testing only)
     - Request human review for new research direction
   ```

7. **Create an hourly checkpoint:**
   ```markdown
   ## Hourly Status (add to heartbeat)
   
   Every hour:
   1. Git push current state
   2. Update STATUS.md with:
      - Experiments this hour
      - Best improvement this hour
      - Current strategy
      - Estimated remaining headroom
   3. If no improvement in 2 hours, log "STALLED" and human can intervene
   ```

**Phase 3: What the Agent Should Do Next**

8. **Recognize the current situation:**
   - Composite 0.07 is excellent (14x faster than qsort)
   - Remaining gains are in the noise floor
   - The benchmark is effectively "solved" given current distributions

9. **Productive next steps (in order of value):**
   - [ ] **Adversarial Testing**: Generate 1000 custom inputs, find any where composite > 0.5
   - [ ] **Code Quality**: Clean up candidate.c, add comments, remove dead code paths
   - [ ] **Robustness**: Test with n = 1M, 10M — does radix sort scale?
   - [ ] **New Benchmarks**: Propose harder distributions (bimodal, zipfian, adversarial-adaptive)
   - [ ] **Write-Up**: Document the algorithm in a clean ALGORITHM.md for human understanding

**Summary: The 8-Hour Autonomy Checklist**

```
□ Structured experiment logging (experiments.jsonl)
□ Real-time STATUS.md updates
□ Stagnation detection (5 experiments < 0.5% improvement)
□ Moonshot protocol for plateaus
□ Victory declaration clause
□ Hourly git push checkpoint
□ 60-second experiment timeout
□ Failed-experiment dedup table
□ Clear "what to do when stuck" protocol
```

---

## Brutal Honesty

**The agent already succeeded.** The current composite of 0.07 is 14x faster than qsort. The research goal (beat qsort) was achieved by experiment 5. Everything after that was optimization within a solved problem.

**The real bottleneck is goal clarity.** The agent doesn't know when to stop, what counts as meaningful progress, or how to recognize diminishing returns. It's optimizing a metric that's already near its floor.

**For true 8-hour autonomy, you need:**
1. A harder benchmark (current one is solved)
2. A meta-goal beyond "minimize composite" (e.g., "minimize worst-case distribution" or "maximize robustness")
3. Automatic pivot when local search exhausts

The infrastructure changes above will help, but the fundamental issue is: **this particular research problem is done.** The agent needs a new mountain to climb.
