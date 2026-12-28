CC ?= cc
STD ?= c11
CFLAGS ?= -O2
WARN := -Wall -Wextra -Werror -pedantic -ffp-contract=off
CPPFLAGS += -Iinclude
LDLIBS += -lm
BUILD ?= build-make
RECKON_INCLUDE ?= ../reckon.h/include
BEAR_INCLUDE ?= ../bear.h
EXAMPLES := $(addprefix $(BUILD)/,convert registry batch)

.PHONY: all test threads examples adapters bench sanitize clean
all: test examples
$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/hogshead.o: src/hogshead.c include/hogshead.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=$(STD) $(WARN) -c $< -o $@
$(BUILD)/test: tests/test_hogshead.c include/hogshead.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=$(STD) $(WARN) $< $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/convert $(BUILD)/registry $(BUILD)/batch: $(BUILD)/%: examples/%.c $(BUILD)/hogshead.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=$(STD) $(WARN) $^ $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/reckon: tests/test_reckon_adapter.c include/hogshead.h include/hogshead_reckon.h $(RECKON_INCLUDE)/reckon.h | $(BUILD)
	$(CC) $(CPPFLAGS) -I$(RECKON_INCLUDE) $(CFLAGS) -std=$(STD) $(WARN) $< $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/bear: tests/test_bear_adapter.c include/hogshead.h include/hogshead_bear.h $(BEAR_INCLUDE)/bear.h | $(BUILD)
	$(CC) $(CPPFLAGS) -I$(BEAR_INCLUDE) $(CFLAGS) -std=c11 $(WARN) $< $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/bench: bench/bench_hogshead.c bench/native.c $(BUILD)/hogshead.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=$(STD) $(WARN) $^ $(LDFLAGS) $(LDLIBS) -o $@
test: $(BUILD)/test
	$(BUILD)/test
adapters: $(BUILD)/reckon $(BUILD)/bear
	$(BUILD)/reckon
	$(BUILD)/bear
$(BUILD)/threads: tests/test_threads.c $(BUILD)/hogshead.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=$(STD) $(WARN) -pthread $^ $(LDFLAGS) $(LDLIBS) -o $@
threads: $(BUILD)/threads
	$(BUILD)/threads
examples: $(EXAMPLES)
bench: $(BUILD)/bench
	$(BUILD)/bench
sanitize:
	$(MAKE) BUILD=$(BUILD)-san CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined" test
clean:
	rm -rf $(BUILD) $(BUILD)-san

# Optional integration test; provide an existing Radix checkout (no fetch).
RADIX_INCLUDE ?= ../radix.h/include
.PHONY: test-radix
test-radix: | $(BUILD)
	$(CC) $(CPPFLAGS) -I$(RADIX_INCLUDE) $(CFLAGS) -std=$(STD) $(WARN) -DHOGSHEAD_USE_RADIX tests/test_hogshead.c tests/radix_impl.c $(LDFLAGS) $(LDLIBS) -o $(BUILD)/test-radix
	$(BUILD)/test-radix

NUMBERWANG_INCLUDE ?= ../mathbits/include
MATHBITS_INCLUDE ?= $(NUMBERWANG_INCLUDE)
.PHONY: test-mathbits test-numberwang
test-mathbits test-numberwang: | $(BUILD)
	$(CC) $(CPPFLAGS) -I$(NUMBERWANG_INCLUDE) $(CFLAGS) -std=$(STD) $(WARN) tests/test_mathbits.c $(LDFLAGS) $(LDLIBS) -o $(BUILD)/test-mathbits
	$(BUILD)/test-mathbits
