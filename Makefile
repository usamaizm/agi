CC ?= cc
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
SOURCES := $(wildcard *.c)
HEADERS := $(wildcard *.h)
TEST_BIN := tests/test_knowledge_graph
TEST_SMOKE_BIN := tests/test_smoke

.PHONY: all test clean
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: $(TEST_BIN) $(TEST_SMOKE_BIN)
	./$(TEST_BIN)
	./$(TEST_SMOKE_BIN)

$(TEST_BIN): tests/test_knowledge_graph.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_knowledge_graph.c knowledge_graph.c -o $@

$(TEST_SMOKE_BIN): tests/test_smoke.c | $(TARGET)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_smoke.c -o $@

clean:
	rm -f $(TARGET) $(TEST_BIN) $(TEST_SMOKE_BIN) state.kb ltm.dat agi_log.txt knowledge.dat wm.dat episodes.dat counterfactuals.dat
	rm -rf build
