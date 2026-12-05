CC ?= cc
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
include build_support/sources.mk
SOURCES := $(AGI_SOURCES)
HEADERS := $(wildcard *.h)
TEST_BINS := tests/test_knowledge_graph tests/test_runtime tests/test_microkernel tests/test_memory tests/test_model_provider tests/test_ltm_truncated
TEST_SMOKE_BIN := tests/test_smoke

.PHONY: all test clean check-source-manifest
all: check-source-manifest $(TARGET)

$(TARGET): check-source-manifest $(SOURCES) $(HEADERS) build_support/sources.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: check-source-manifest $(TEST_BINS) $(TEST_SMOKE_BIN)
	./tests/test_knowledge_graph
	./tests/test_runtime
	./tests/test_microkernel
	./tests/test_memory
	./tests/test_model_provider
	./tests/test_ltm_truncated
	./$(TEST_SMOKE_BIN)

tests/test_knowledge_graph: tests/test_knowledge_graph.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_knowledge_graph.c knowledge_graph.c -o $@

tests/test_runtime: tests/test_runtime.c port.c port.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_runtime.c port.c -o $@ $(LDLIBS)

tests/test_microkernel: tests/test_microkernel.c microkernel.c port.c microkernel.h port.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_microkernel.c microkernel.c port.c -o $@ $(LDLIBS)

tests/test_memory: tests/test_memory.c memory.c memory.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_memory.c memory.c module.c context.c -o $@ $(LDLIBS)

tests/test_model_provider: tests/test_model_provider.c model_provider.c model_provider.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_model_provider.c model_provider.c -o $@ $(LDLIBS)

tests/test_ltm_truncated: tests/test_ltm_truncated.c long_term_memory.c long_term_memory.h resource.c resource.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ltm_truncated.c long_term_memory.c resource.c -o $@ $(LDLIBS)

$(TEST_SMOKE_BIN): tests/test_smoke.c | $(TARGET)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_smoke.c -o $@

check-source-manifest:
	python3 build_support/check_source_manifest.py

clean:
	rm -f $(TARGET) $(TEST_BINS) $(TEST_SMOKE_BIN) state.kb ltm.dat agi_log.txt knowledge.dat semantic_web.dat memory.dat wm.dat episodes.dat counterfactuals.dat
	rm -rf build
