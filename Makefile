CC ?= cc
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
SOURCES := $(wildcard *.c)
HEADERS := $(wildcard *.h)
TEST_BINS := tests/test_knowledge_graph tests/test_ltm_truncated

.PHONY: all test clean
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: $(TEST_BINS)
	./tests/test_knowledge_graph
	./tests/test_ltm_truncated

tests/test_knowledge_graph: tests/test_knowledge_graph.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_knowledge_graph.c knowledge_graph.c -o $@

tests/test_ltm_truncated: tests/test_ltm_truncated.c long_term_memory.c long_term_memory.h resource.c resource.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ltm_truncated.c long_term_memory.c resource.c -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET) $(TEST_BINS) state.kb ltm.dat agi_log.txt
	rm -rf build
