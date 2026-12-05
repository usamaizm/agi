CC ?= cc
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
SOURCES := $(wildcard *.c)
HEADERS := $(wildcard *.h)
TEST_BIN := tests/test_knowledge_graph

.PHONY: all test clean
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): tests/test_knowledge_graph.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_knowledge_graph.c knowledge_graph.c -o $@

clean:
	rm -f $(TARGET) $(TEST_BIN) state.kb ltm.dat agi_log.txt
	rm -rf build
