CC              ?= cc
AR              ?= ar
RM              ?= rm -f
CFLAGS          ?= -Wall -Wextra -Werror -std=gnu11 -g3
CPPFLAGS        ?=

REL_DIR         := $(shell realpath --relative-to="$(ROOT_DIR)" .)
DIR_NAME        := $(notdir $(REL_DIR))

# Every product includes headers as "genesis/...", resolved through include/genesis (symlink to
# src/lib, which links standards/ and core/), exactly as an installed copy would.
INCLUDE_DIRS := $(ROOT_DIR)/include

CPPFLAGS        += $(addprefix -I,$(INCLUDE_DIRS)) -MMD -MP

SRC_FILES       := $(wildcard *.c) $(wildcard _internal_/*.c) $(wildcard _internal_/*/*.c)
OBJ_FILES       := $(patsubst %.c,$(BUILD_DIR)/obj/$(REL_DIR)/%.o,$(SRC_FILES))
DEP_FILES       := $(OBJ_FILES:.o=.d)
ARCHIVE         := $(BUILD_DIR)/modules/$(REL_DIR)/lib$(DIR_NAME).a

.PHONY: local clean-local

ifneq ($(strip $(SRC_FILES)),)
local: $(ARCHIVE)
else
local:
	@:
endif

$(ARCHIVE): $(OBJ_FILES)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

$(BUILD_DIR)/obj/$(REL_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean-local:
	$(RM) $(OBJ_FILES) $(DEP_FILES) $(ARCHIVE)

-include $(DEP_FILES)
