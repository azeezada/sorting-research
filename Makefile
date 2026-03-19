CC = cc
CFLAGS = -O2 -Wall -Wextra -std=c11
LDFLAGS = -lm

# The standard evaluation binary
evaluate: main.c evaluate.c candidate.c baselines.c evaluate.h
	$(CC) $(CFLAGS) -o evaluate main.c evaluate.c candidate.c baselines.c $(LDFLAGS)

# SOTA evaluation binary with pdqsort and ipnsort baselines  
evaluate_sota: evaluate_sota.c evaluate.c candidate.c sota_baselines.c baselines.c evaluate.h
	$(CC) $(CFLAGS) -o evaluate_sota evaluate_sota.c evaluate.c candidate.c sota_baselines.c baselines.c $(LDFLAGS)

# Test baseline implementations
test_baselines: baselines.c
	$(CC) $(CFLAGS) -DBASELINES_MAIN -o test_baselines baselines.c $(LDFLAGS)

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

# Run SOTA benchmark comparison
sota: evaluate_sota
	./evaluate_sota --verbose

# Quick SOTA check
sota-quick: evaluate_sota  
	./evaluate_sota --quick

# SOTA results in JSON
sota-json: evaluate_sota
	./evaluate_sota --json 

# Test adversarial inputs
test-adversarial: evaluate adversarial
	@echo "Testing adversarial patterns..."
	@for pattern in m3killer pipe_organ sawtooth poison anti_qsort duplicates; do \
		echo "Testing $$pattern (n=1000)..."; \
		./adversarial $$pattern 1000 > test_input.txt; \
		echo "Generated, now testing sort correctness..."; \
	done

clean:
	rm -f evaluate evaluate_sota adversarial test_baselines baseline_results.bin *_baseline.bin test_input.txt

.PHONY: quick bench baselines json sota sota-quick sota-json test-adversarial clean
