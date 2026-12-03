NAME := genesis
VERSION := 0.1.0
AR ?= ar
RM ?= rm -f
BUILD_DIR := build
TARGET := $(BUILD_DIR)/lib$(NAME).a
ARCHIVE_STAGE := $(BUILD_DIR)/archive-objects
MODULE_DIRS := $(patsubst %/,%,$(dir $(shell find src/core src/standards src/lib -name makefile -print)))
MODULE_SOURCES := $(foreach dir,$(MODULE_DIRS),$(wildcard \
	$(dir)/*.c $(dir)/_internal_/*.c $(dir)/_internal_/*/*.c))
PREFIX ?= /usr/local
DESTDIR ?=
LIBDIR := $(PREFIX)/lib
INCLUDEDIR := $(PREFIX)/include
PKGCONFIGDIR := $(LIBDIR)/pkgconfig
MODULE_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(MODULE_SOURCES))

.DEFAULT_GOAL := all
.PHONY: all clean core fclean help install lib norm re standard standards test uninstall

## Construit build/libgenesis.a (core, standards et lib).
all: $(TARGET)

## Construit seulement le produit core.
core:
	$(MAKE) -C src/core

## Construit seulement le produit standards.
standard:
	$(MAKE) -C src/standards

standards: standard

## Construit le produit lib et ses dépendances.
lib:
	$(MAKE) -C src/lib

$(TARGET): lib
	@mkdir -p $(dir $@)
	@$(RM) -r $(ARCHIVE_STAGE)
	@mkdir -p $(ARCHIVE_STAGE)
	@set -e; for object in $(MODULE_OBJECTS); do \
		name=$$(printf '%s' "$${object#$(BUILD_DIR)/obj/}" | tr / @); \
		ln -s "$(CURDIR)/$$object" "$(ARCHIVE_STAGE)/$$name"; \
	done
	@$(RM) $@
	$(AR) rcs $@ $(ARCHIVE_STAGE)/*.o

## Lance toute la suite de tests (voir docs/testing.md).
test:
	$(MAKE) -C tests test

## Vérifie la norme.
norm:
	$(MAKE) -C tests norm

## Retire les objets et l'archive.
clean:
	$(MAKE) -C tests clean
	$(MAKE) -C src/lib clean
	$(MAKE) -C src/standards clean
	$(MAKE) -C src/core clean
	$(RM) -r $(ARCHIVE_STAGE)
	$(RM) $(TARGET)

## Comme clean, et retire tout build/.
fclean: clean
	$(RM) -r $(BUILD_DIR)

## Reconstruit tout depuis zéro.
re: fclean all

## Installe l'archive, les en-têtes genesis/ et genesis.pc sous PREFIX (défaut /usr/local, DESTDIR supporté).
install: all
	install -d "$(DESTDIR)$(LIBDIR)" "$(DESTDIR)$(INCLUDEDIR)" "$(DESTDIR)$(PKGCONFIGDIR)"
	install -m 644 $(TARGET) "$(DESTDIR)$(LIBDIR)/"
	@# -L follows include/genesis and the core/standards links into a plain tree
	cd include && find -L genesis -name '*.h' -exec install -D -m 644 {} "$(DESTDIR)$(INCLUDEDIR)/{}" \;
	sed -e 's|@PREFIX@|$(PREFIX)|' -e 's|@VERSION@|$(VERSION)|' genesis.pc.in \
		> "$(DESTDIR)$(PKGCONFIGDIR)/genesis.pc"

## Retire ce que make install a posé sous PREFIX (mêmes PREFIX et DESTDIR).
uninstall:
	$(RM) "$(DESTDIR)$(LIBDIR)/lib$(NAME).a" "$(DESTDIR)$(PKGCONFIGDIR)/genesis.pc"
	$(RM) -r "$(DESTDIR)$(INCLUDEDIR)/genesis"

## Affiche cette aide.
help:
	@sh scripts/make/help.sh Makefile
