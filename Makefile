# EnseaSH - one executable per question
#
#   make            build every question found in src/ (bin/q1, bin/q2, ...)
#                   and point ./enseash at the latest one
#   make q3         build only question 3
#   make run Q=3    build and run question 3 (default: latest)
#   make check      rebuild with sanitizers (address + undefined behaviour)
#   make format     reformat sources with clang-format
#   make clean      remove build outputs

CC      := gcc
CFLAGS  := -std=gnu11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
           -Werror -g -O0
LDFLAGS :=

SRC_DIR := src
BIN_DIR := bin

# Source files are named qN_<topic>.c (e.g. q1_welcome.c)
SOURCES   := $(wildcard $(SRC_DIR)/q*_*.c)
QUESTIONS := $(sort $(foreach src,$(SOURCES),$(firstword $(subst _, ,$(notdir $(src))))))
BINARIES  := $(addprefix $(BIN_DIR)/,$(QUESTIONS))
LATEST    := $(lastword $(shell printf '%s\n' $(QUESTIONS) | sort -V))
HEADERS   := $(wildcard $(SRC_DIR)/*.h)

Q ?= $(patsubst q%,%,$(LATEST))

.PHONY: all run check format clean $(QUESTIONS)

all: $(BINARIES)
	@if [ -n "$(LATEST)" ]; then ln -sf $(BIN_DIR)/$(LATEST) enseash; \
	  echo "./enseash -> $(BIN_DIR)/$(LATEST)"; fi

# Shortcut targets: `make q3` builds bin/q3
$(QUESTIONS): %: $(BIN_DIR)/%

# bin/qN is built from the single file src/qN_*.c
.SECONDEXPANSION:
$(BIN_DIR)/%: $$(wildcard $(SRC_DIR)/$$*_*.c) $(HEADERS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $@

run: $(BIN_DIR)/q$(Q)
	./$(BIN_DIR)/q$(Q)

check: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
check: LDFLAGS += -fsanitize=address,undefined
check: clean all

format:
	clang-format -i $(SRC_DIR)/*.c $(HEADERS)

clean:
	$(RM) -r $(BIN_DIR) enseash
