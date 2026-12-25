CC     := gcc
CFLAGS := -std=c11 -Wall -Wextra -O2 -g -Iinclude
LDLIBS := -lm

# Overridden by the asan target, which re-invokes make with its own
# BUILD dir so sanitized and normal objects never mix.
BUILD        := build
EXTRA_CFLAGS :=

ASAN_FLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer

SRC     := $(wildcard src/*.c)
LIB_SRC := $(filter-out src/main.c,$(SRC))
OBJ     := $(SRC:src/%.c=$(BUILD)/obj/%.o)
LIB_OBJ := $(LIB_SRC:src/%.c=$(BUILD)/obj/%.o)
TESTS   := $(patsubst tests/%.c,$(BUILD)/tests/%,$(wildcard tests/test_*.c))

.PHONY: all test asan clean

all: $(BUILD)/nn

$(BUILD)/nn: $(OBJ)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $^ -o $@ $(LDLIBS)

# -MMD -MP writes a .d file per object listing the headers it includes,
# so editing a header rebuilds everything that depends on it.
$(BUILD)/obj/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) -MMD -MP -c $< -o $@

# Each tests/test_*.c is its own program, linked against everything in
# src/ except main.c.
$(BUILD)/tests/%: tests/%.c $(LIB_OBJ)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) -MMD -MP $< $(LIB_OBJ) -o $@ $(LDLIBS)

# Runs every test even if one fails or crashes; exits non-zero if any failed.
test: $(TESTS)
	@if [ -z "$(TESTS)" ]; then echo "no tests"; exit 0; fi; \
	fail=0; \
	for t in $(TESTS); do \
		if ./$$t; then echo "PASS $$t"; else echo "FAIL $$t"; fail=1; fi; \
	done; \
	exit $$fail

asan:
	$(MAKE) BUILD=build/asan EXTRA_CFLAGS="$(ASAN_FLAGS)" all test

clean:
	rm -rf build

-include $(OBJ:.o=.d) $(TESTS:=.d)
