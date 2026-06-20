# Makefile for libargparse
#
# Common targets:
#   make            build the static library (libargparse.a)
#   make shared     build the shared library (libargparse.so)
#   make test       build and run the test suite
#   make examples   build the example programs
#   make install    install header + libraries under $(PREFIX)
#   make clean      remove all build artifacts

NAME      := argparse
STATIC    := lib$(NAME).a
SHARED    := lib$(NAME).so

CC        ?= cc
AR        ?= ar
CFLAGS    ?= -std=c99 -Wall -Wextra -Wpedantic -O2
CPPFLAGS  += -Iinclude
PREFIX    ?= /usr/local

BUILD_DIR := build
SRC       := $(wildcard src/*.c)
OBJ       := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC))

TEST_SRC  := $(wildcard tests/test_*.c)
TEST_BIN  := $(patsubst tests/%.c,$(BUILD_DIR)/%,$(TEST_SRC))

EX_SRC    := $(wildcard examples/*.c)
EX_BIN    := $(patsubst examples/%.c,$(BUILD_DIR)/%,$(EX_SRC))

.PHONY: all static shared test examples install uninstall clean

all: static

static: $(STATIC)

$(STATIC): $(OBJ)
	$(AR) rcs $@ $^

shared: $(SHARED)

$(SHARED): $(SRC)
	$(CC) $(CFLAGS) $(CPPFLAGS) -fPIC -shared -o $@ $(SRC)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# --- Tests ----------------------------------------------------------------

test: $(TEST_BIN)
	@fail=0; \
	for t in $(TEST_BIN); do \
		echo "==> $$t"; \
		$$t || fail=1; \
	done; \
	if [ $$fail -eq 0 ]; then echo "ALL TESTS PASSED"; else echo "TESTS FAILED"; exit 1; fi

$(BUILD_DIR)/test_%: tests/test_%.c $(STATIC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -Itests $< $(STATIC) -o $@

# --- Examples -------------------------------------------------------------

examples: $(EX_BIN)

$(BUILD_DIR)/%: examples/%.c $(STATIC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(STATIC) -o $@

# --- Install --------------------------------------------------------------

install: static
	install -d $(DESTDIR)$(PREFIX)/include
	install -d $(DESTDIR)$(PREFIX)/lib
	install -m 644 include/argparse.h $(DESTDIR)$(PREFIX)/include/
	install -m 644 $(STATIC) $(DESTDIR)$(PREFIX)/lib/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/include/argparse.h
	rm -f $(DESTDIR)$(PREFIX)/lib/$(STATIC)
	rm -f $(DESTDIR)$(PREFIX)/lib/$(SHARED)

clean:
	rm -rf $(BUILD_DIR) $(STATIC) $(SHARED)
