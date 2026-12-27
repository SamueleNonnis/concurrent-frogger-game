# frogger vs plants - same game with processes and with threads
#
#   make             both versions
#   make processes   build/frogger-processes
#   make threads     build/frogger-threads
#   make asan        both versions with AddressSanitizer in build/asan
#   make ubsan       both versions with UndefinedBehaviorSanitizer in build/ubsan
#   make tsan        thread version with ThreadSanitizer in build/tsan
#   make clean       remove build

CC = gcc
CPPFLAGS = -Iinclude
CFLAGS = -O2 -g
WARNINGS = -Wall -Wextra -Wpedantic
LDLIBS = -lncurses
BUILD = build

COMMON_OBJ = $(patsubst src/%.c,$(BUILD)/%.o,$(wildcard src/common/*.c))
PROCESSES_OBJ = $(patsubst src/%.c,$(BUILD)/%.o,$(wildcard src/processes/*.c))
THREADS_OBJ = $(patsubst src/%.c,$(BUILD)/%.o,$(wildcard src/threads/*.c))

.PHONY: all processes threads asan ubsan tsan clean

all: processes threads
processes: $(BUILD)/frogger-processes
threads: $(BUILD)/frogger-threads

$(BUILD)/frogger-processes: $(COMMON_OBJ) $(PROCESSES_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/frogger-threads: $(COMMON_OBJ) $(THREADS_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -lpthread -o $@

# -MMD writes the header dependencies next to each object
$(BUILD)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -MMD -MP -c $< -o $@

-include $(COMMON_OBJ:.o=.d) $(PROCESSES_OBJ:.o=.d) $(THREADS_OBJ:.o=.d)

# one full build for each sanitizer with -O1 for readable stack traces
SANITIZER_CFLAGS = -O1 -g -fno-omit-frame-pointer

asan:
	$(MAKE) all BUILD=$(BUILD)/asan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=address -fsanitize-recover=address"

# bounds-strict checks the arrays inside a structure too
ubsan:
	$(MAKE) all BUILD=$(BUILD)/ubsan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=undefined -fsanitize=bounds-strict"

tsan:
	$(MAKE) threads BUILD=$(BUILD)/tsan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=thread"

clean:
	rm -rf build
