CC = cc
CFLAGS = -O2 -Wall -Wextra -std=c11
LDFLAGS = -lm

# The evaluation binary
evaluate: main.c evaluate.c candidate.c evaluate.h
	$(CC) $(CFLAGS) -o evaluate main.c evaluate.c candidate.c $(LDFLAGS)

# Quick correctness check
quick: evaluate
	./evaluate --quick

# Full benchmark
bench: evaluate
	./evaluate

# Generate baselines
baselines: evaluate
	./evaluate --baselines

# JSON output
json: evaluate
	./evaluate --json

clean:
	rm -f evaluate baseline_results.bin

.PHONY: quick bench baselines json clean
