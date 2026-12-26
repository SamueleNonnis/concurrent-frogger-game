# Frogger VS Plants: the same game as processes and as threads.
#
#   make             both versions
#   make processes   build/frogger-processes
#   make threads     build/frogger-threads
#   make asan        both versions with AddressSanitizer, in build/asan
#   make ubsan       both versions with UndefinedBehaviorSanitizer, in build/ubsan
#   make tsan        the thread version with ThreadSanitizer, in build/tsan
#   make clean       remove build

CC = gcc
CFLAGS = -O2 -g
WARNINGS = -Wall -Wextra -Wpedantic
LDLIBS = -lncurses
BUILD = build

PROCESSES_DIR = versione_processi
THREADS_DIR = versione_thread

PROCESSES_OBJ = $(patsubst $(PROCESSES_DIR)/%.c,$(BUILD)/processes/%.o,$(wildcard $(PROCESSES_DIR)/*.c))
THREADS_OBJ = $(patsubst $(THREADS_DIR)/%.c,$(BUILD)/threads/%.o,$(wildcard $(THREADS_DIR)/*.c))

.PHONY: all processes threads asan ubsan tsan clean

all: processes threads
processes: $(BUILD)/frogger-processes
threads: $(BUILD)/frogger-threads

$(BUILD)/frogger-processes: $(PROCESSES_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/frogger-threads: $(THREADS_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -lpthread -o $@

# -MMD writes the header dependencies of each object next to it.
$(BUILD)/processes/%.o: $(PROCESSES_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(WARNINGS) -MMD -MP -c $< -o $@

$(BUILD)/threads/%.o: $(THREADS_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(WARNINGS) -MMD -MP -c $< -o $@

-include $(PROCESSES_OBJ:.o=.d) $(THREADS_OBJ:.o=.d)

# Each sanitizer is a full build in its own directory. -O1 keeps the stack traces readable.
SANITIZER_CFLAGS = -O1 -g -fno-omit-frame-pointer

asan:
	$(MAKE) all BUILD=$(BUILD)/asan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=address -fsanitize-recover=address"

# bounds-strict also checks the arrays inside a structure.
ubsan:
	$(MAKE) all BUILD=$(BUILD)/ubsan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=undefined -fsanitize=bounds-strict"

tsan:
	$(MAKE) threads BUILD=$(BUILD)/tsan CFLAGS="$(SANITIZER_CFLAGS) -fsanitize=thread"

clean:
	rm -rf build
