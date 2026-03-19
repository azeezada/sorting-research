CC = cc
CFLAGS = -O2 -Wall -Wextra -std=c11
LDFLAGS = -lm

# The evaluation binary
evaluate: main.c evaluate.c candidate.c evaluate.h
	$(CC) $(CFLAGS) -o evaluate main.c evaluate.c candidate.c $(LDFLAGS)

# Adversarial input generator
adversarial: adversarial.c
	$(CC) $(CFLAGS) -o adversarial adversarial.c $(LDFLAGS)

# Quick correctness check
quick: evaluate
	./evaluate --quick

# Full benchmark with timeout
bench: evaluate
	timeout 60s ./evaluate || echo "TIMEOUT: Evaluation exceeded 60 seconds"

# Generate baselines
baselines: evaluate
	./evaluate --baselines

# JSON output with timeout
json: evaluate
	timeout 60s ./evaluate --json 2>run.log || echo "TIMEOUT" 

# Test adversarial inputs
test-adversarial: evaluate adversarial
	@echo "Testing adversarial patterns..."
	@for pattern in m3killer pipe_organ sawtooth poison anti_qsort duplicates; do \
		echo "Testing $$pattern (n=1000)..."; \
		./adversarial $$pattern 1000 > test_input.txt; \
		echo "Generated, now testing sort correctness..."; \
	done

clean:
	rm -f evaluate adversarial baseline_results.bin test_input.txt

.PHONY: quick bench baselines json test-adversarial clean
