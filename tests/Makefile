# Genesis tests: control programs (controls/) driven by Probe cases (cases/).
# Probe is pinned in ../third_party/dist and extracted by ../scripts/build-deps.sh.
#
# Variables: CASES="<Probe selectors>" (e.g. CASES="buffer/ 3-9"), PYTHON,
#            CC, AR, CPPCHECK, VALGRIND.

CC       ?= cc
AR       ?= ar
RM       ?= rm -f
PYTHON   ?= python3
CPPCHECK ?= cppcheck
VALGRIND ?= valgrind
CASES    ?=

BUILD_DIR := ../build
TB        := $(BUILD_DIR)/tests
TARGET    := $(BUILD_DIR)/libgenesis.a
PROBE_DIR := $(BUILD_DIR)/vendor/probe
PROBE     = PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$(PROBE_DIR)" $(PYTHON) -m probe

# Library sources: every module directory that has a makefile (as ../Makefile).
MODULE_DIRS    := $(patsubst %/,%,$(dir $(shell find ../src/core ../src/standards ../src/lib -name makefile -print)))
MODULE_SOURCES := $(foreach dir,$(MODULE_DIRS),$(wildcard \
	$(dir)/*.c $(dir)/_internal_/*.c $(dir)/_internal_/*/*.c))
MODULE_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/obj/src/%.o,$(patsubst ../src/%,%,$(MODULE_SOURCES)))

LIB_CFLAGS   := -std=gnu11 -Wall -Wextra -Werror -g3
LIB_CPPFLAGS := -I../src/standards -I../src/core -I../src -I../src/lib \
	-I../src/lib/files -I../src/lib/interface

CONTROLS     := $(sort $(basename $(notdir $(wildcard controls/*.c))))
CTL_CFLAGS   := -std=c11 -pedantic -Wall -Wextra -Werror -Wstrict-prototypes -g3
CTL_CPPFLAGS := -D_POSIX_C_SOURCE=200809L -Icontrols -I../src -I../src/core \
	-I../src/lib -I../src/lib/interface -I../src/standards

SAN_FLAGS    := -fno-omit-frame-pointer -fsanitize=address,undefined
BUCKET_FLAGS := -DMEM_MANAGER_TYPE=0
# Controls also built against the bucket memory manager.
BUCKET_CONTROLS := memory memory_arena

ASAN_OPTIONS  ?= detect_leaks=1:halt_on_error=1
UBSAN_OPTIONS ?= halt_on_error=1:print_stacktrace=1
VALGRIND_CMD  = $(VALGRIND) --quiet --leak-check=full --show-leak-kinds=all \
	--errors-for-leak-kinds=all --error-exitcode=99

# Sources held to strict ISO C11 (-pedantic): the reviewed modules.
STRICT_SOURCES := $(wildcard \
	../src/core/*/*.c ../src/core/*/_internal_/*.c \
	../src/lib/error/*.c ../src/lib/error/_internal_/*.c \
	../src/lib/memory/*.c ../src/lib/memory/_internal_/*.c \
	../src/lib/random/random.c ../src/lib/times/convert.c \
	../src/lib/interface/log/*.c ../src/lib/interface/log/_internal_/*.c \
	../src/lib/interface/format/*.c ../src/lib/interface/format/_internal_/*.c \
	../src/lib/interface/format/_internal_/builtins/_colors.c \
	../src/lib/interface/format/_internal_/builtins/_uuid.c \
	../src/lib/types/uuid/*.c ../src/lib/types/uuid/_internal_/*.c)

.PHONY: test test-strict test-cases test-cases-list test-sanitize test-bucket \
	test-valgrind test-cppcheck norm test-archive test-dev-format controls deps probe-available \
	clean distclean

.DEFAULT_GOAL := test

## Full suite: strict C11, Probe cases (plain, bucket), sanitizers,
## Valgrind and Cppcheck.
test:
	$(MAKE) test-strict
	$(MAKE) test-cases
	$(MAKE) test-bucket
	$(MAKE) test-sanitize
	$(MAKE) test-valgrind
	$(MAKE) test-cppcheck

# --- flavors: one object tree and archive each --------------------------------
# $(1) flavor name, $(2) extra compile/link flags.
define FLAVOR_RULES
$(TB)/$(1)/obj/%.o: ../src/%.c
	@mkdir -p $$(@D)
	$$(CC) $$(LIB_CFLAGS) $(2) $$(LIB_CPPFLAGS) -MMD -MP -c $$< -o $$@

# Objects are staged under unique names: several modules share basenames.
$(TB)/$(1)/libgenesis.a: $$(patsubst ../src/%.c,$(TB)/$(1)/obj/%.o,$$(MODULE_SOURCES))
	@rm -rf $(TB)/$(1)/stage $$@
	@mkdir -p $(TB)/$(1)/stage
	@set -e; for object in $$^; do \
		name=$$$$(printf '%s' "$$$${object#$(TB)/$(1)/obj/}" | tr / @); \
		ln -s "$$(CURDIR)/$$$$object" "$(TB)/$(1)/stage/$$$$name"; \
	done
	$$(AR) rcs $$@ $(TB)/$(1)/stage/*.o

$(TB)/$(1)/support/control.o: controls/support/control.c controls/support/control.h
	@mkdir -p $$(@D)
	$$(CC) $$(CTL_CFLAGS) $(2) $$(CTL_CPPFLAGS) -c $$< -o $$@

$(TB)/$(1)/controls/%: controls/%.c $(TB)/$(1)/support/control.o $(TB)/$(1)/libgenesis.a
	@mkdir -p $$(@D)
	$$(CC) $$(CTL_CFLAGS) $(2) $$(CTL_CPPFLAGS) -MMD -MP $$< \
		$(TB)/$(1)/support/control.o $(TB)/$(1)/libgenesis.a -lm $(2) -o $$@
endef

$(eval $(call FLAVOR_RULES,plain,))
$(eval $(call FLAVOR_RULES,san,$(SAN_FLAGS)))
$(eval $(call FLAVOR_RULES,bucket,$(BUCKET_FLAGS)))
$(eval $(call FLAVOR_RULES,bucket-san,$(BUCKET_FLAGS) $(SAN_FLAGS)))

PLAIN_BINS      := $(addprefix $(TB)/plain/controls/,$(CONTROLS))
SAN_BINS        := $(addprefix $(TB)/san/controls/,$(CONTROLS))
BUCKET_BINS     := $(addprefix $(TB)/bucket/controls/,$(BUCKET_CONTROLS))
BUCKET_SAN_BINS := $(addprefix $(TB)/bucket-san/controls/,$(BUCKET_CONTROLS))
BUCKET_CASES    := $(addsuffix /,$(BUCKET_CONTROLS))

-include $(shell find $(TB) -name '*.d' 2>/dev/null)

## Build the plain control programs without running them.
controls: $(PLAIN_BINS)

# --- Probe --------------------------------------------------------------------

## Extract the pinned Probe archive under build/vendor/probe.
deps:
	@sh ../scripts/build-deps.sh

## Check that PyYAML and jsonschema, required by Probe, are installed.
probe-available:
	@$(PYTHON) -c 'import jsonschema, yaml' 2>/dev/null || { \
		echo 'Probe: install jsonschema and PyYAML (python3-jsonschema python3-yaml)' >&2; \
		exit 1; }

## Run the Probe cases against the plain controls (CASES selects).
test-cases: $(PLAIN_BINS) deps probe-available
	GENESIS_CONTROLS="$(CURDIR)/$(TB)/plain/controls" $(PROBE) -p project.yml $(CASES)

## List the numbered Probe cases (CASES applies the selection).
test-cases-list: deps probe-available
	@$(PROBE) -p project.yml --list $(CASES)

## Run the memory cases against the bucket memory manager.
test-bucket: $(BUCKET_BINS) deps probe-available
	GENESIS_CONTROLS="$(CURDIR)/$(TB)/bucket/controls" $(PROBE) -q -p project.yml $(BUCKET_CASES)

## Run the cases under AddressSanitizer and UndefinedBehaviorSanitizer.
test-sanitize: $(SAN_BINS) $(BUCKET_SAN_BINS) deps probe-available
	GENESIS_CONTROLS="$(CURDIR)/$(TB)/san/controls" \
		ASAN_OPTIONS='$(ASAN_OPTIONS)' UBSAN_OPTIONS='$(UBSAN_OPTIONS)' \
		$(PROBE) -q -p project.yml $(CASES)
	GENESIS_CONTROLS="$(CURDIR)/$(TB)/bucket-san/controls" \
		ASAN_OPTIONS='$(ASAN_OPTIONS)' UBSAN_OPTIONS='$(UBSAN_OPTIONS)' \
		$(PROBE) -q -p project.yml $(BUCKET_CASES)

## Run the cases under Valgrind Memcheck (errors or leaks exit 99).
test-valgrind: $(PLAIN_BINS) deps probe-available
	GENESIS_CONTROLS="$(CURDIR)/$(TB)/plain/controls" \
		GENESIS_CONTROL_WRAPPER='$(VALGRIND_CMD)' \
		$(PROBE) -q -p project.yml $(CASES)

# --- static checks ------------------------------------------------------------

## Compile the reviewed modules as strict ISO C11 (-pedantic), no output.
test-strict:
	$(CC) -std=c11 -pedantic -Wall -Wextra -Werror -Wstrict-prototypes \
		-D_POSIX_C_SOURCE=200809L -fsyntax-only -I../src -I../src/core \
		-I../src/lib -I../src/lib/interface -I../src/standards $(STRICT_SOURCES)

## Cppcheck on standards, core and lib (project: genesis.cppcheck).
## Project files cannot hold the checks, exit code or inline suppressions.
test-cppcheck: $(TB)/cppcheck/.project

# The analysis cache does not notice project changes: reset it on each edit.
$(TB)/cppcheck/.project: genesis.cppcheck
	@rm -rf $(TB)/cppcheck
	@mkdir -p $(TB)/cppcheck
	@touch $@

test-cppcheck:
	$(CPPCHECK) --project=genesis.cppcheck -q \
		--enable=warning,style,performance,portability \
		--error-exitcode=1 --inline-suppr

norm: test-cppcheck

## Optional local check of the ignored .dev/main.c format demo.
test-dev-format:
	$(MAKE) -C .. all
	@mkdir -p $(TB)/dev
	$(CC) -std=gnu11 -Wall -Wextra -Werror -g3 -I../src -I../src/core \
		-I../src/lib -I../src/standards ../.dev/main.c $(TARGET) -lm \
		-o $(TB)/dev/format
	sh dev/format_demo.sh $(TB)/dev/format

## Check that the root archive holds every module object exactly once.
test-archive:
	$(MAKE) -C .. all
	@test $(words $(MODULE_OBJECTS)) -eq $$($(AR) t $(TARGET) | wc -l)
	@test -z "$$($(AR) t $(TARGET) | sort | uniq -d)"

clean:
	$(RM) -r $(TB)

## Like clean, and also remove the extracted Probe.
distclean: clean
	$(RM) -r $(BUILD_DIR)/vendor
