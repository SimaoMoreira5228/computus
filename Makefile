CC ?= cc
CFLAGS ?= -O2
WARNINGS = -std=c11 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes
CPPFLAGS = -Ivendor -Isrc
BUILD = build
CLI = $(BUILD)/abbot
TESTS = $(BUILD)/test_computus
CORE = src/computus.c src/isa.c src/roman.c src/assembler.c src/machine.c src/render.c src/scriptorium.c
TEST_SOURCES = tests/run_tests.c tests/support.c tests/test_roman.c tests/test_isa.c tests/test_assembler.c \
	tests/test_machine.c tests/test_scriptorium.c tests/test_easter.c

all: $(CLI)

$(BUILD):
	mkdir -p $(BUILD)

$(CLI): src/abbot.c $(CORE) vendor/safec.h | $(BUILD)
	$(CC) $(CFLAGS) $(WARNINGS) $(CPPFLAGS) src/abbot.c -o $@

$(TESTS): $(TEST_SOURCES) $(CORE) vendor/safec.h | $(BUILD)
	$(CC) $(CFLAGS) $(WARNINGS) $(CPPFLAGS) tests/run_tests.c -o $@

test: $(TESTS) $(CLI)
	./$(TESTS)
	./tests/cli.sh ./$(CLI)

check-safe:
	safecc -fsyntax-only $(CPPFLAGS) src/abbot.c
	safecc -fsyntax-only $(CPPFLAGS) tests/run_tests.c

safe: | $(BUILD)
	safecc -O2 $(CPPFLAGS) src/abbot.c -o $(BUILD)/abbot-safe
	safecc -O2 $(CPPFLAGS) tests/run_tests.c -o $(BUILD)/test_computus_safe
	./$(BUILD)/test_computus_safe
	./tests/cli.sh ./$(BUILD)/abbot-safe

clean:
	rm -rf $(BUILD)

.PHONY: all test check-safe safe clean
