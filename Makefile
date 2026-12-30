# ReAction gadget classes for AmigaOS 3.2: dirtree.gadget, minimap.gadget
# Cross build with bebbo's amiga-gcc (m68k-amigaos-gcc) and NDK 3.2.

PREFIX  ?= /opt/amiga
HOST_CC ?= cc
CC      := $(PREFIX)/bin/m68k-amigaos-gcc
STRIP   := $(PREFIX)/bin/m68k-amigaos-strip
SFDC    := $(PREFIX)/bin/sfdc

# Objects and .debug files go to B, the finished classes to O. A project
# with this repository as a submodule sets both and DEVKIT to paths of its
# own, so the submodule stays clean and its nested one is not needed:
#   make -C external/... B=/abs/build O=/abs/bin DEVKIT=/abs/amiga-devkit classes
B       ?= build
O       ?= bin

DEVKIT  ?= amiga-devkit
ifeq ($(wildcard $(DEVKIT)/make/charcheck.mk),)
$(error $(DEVKIT) is missing: git submodule update --init)
endif

CLASSES := dirtree minimap
GADGETS := $(foreach c,$(CLASSES),$(O)/$(c).gadget)
CFLAGS  := -std=gnu99 -m68000 -msoft-float -Os -fno-common -fomit-frame-pointer -fno-toplevel-reorder \
           -Wall -Wextra -Wshadow -Wconversion -Wno-pointer-sign -MMD -MP -Iinclude -Isrc/common
LIBS    := -L$(PREFIX)/m68k-amigaos/libnix/lib -Wl,--start-group -lgcc -lnix -lnix20 -Wl,--end-group

HOST_CFLAGS := -std=c99 -g -O1 -fsanitize=address,undefined -Wall -Wextra -Wshadow -Wconversion

LATIN1  := $(wildcard src/*/*.c src/*/*.h include/*/*.h sfd/*.sfd tests/*.c demo/*.c package/*) LICENSE Makefile

.PHONY: all classes demo check headers icons dist clean
all: charcheck classes demo
classes: $(GADGETS)
demo: $(O)/GadgetDemo

# Included after "all" so that charcheck does not become the default goal.
include $(DEVKIT)/make/charcheck.mk

# The library frame (src/common/classlib.c) is compiled per class with its
# class_config.h and linked first: the library's entry must be in front.
# $(1): class name
define CLASS_RULES
$(1)_OBJECTS := $$(B)/$(1)/classlib.o $$(patsubst src/$(1)/%.c,$$(B)/$(1)/%.o,$$(wildcard src/$(1)/*.c))
DEPS += $$($(1)_OBJECTS:.o=.d)

$$(B)/$(1)/classlib.o: src/common/classlib.c
	@mkdir -p $$(dir $$@)
	$$(CC) $$(CFLAGS) -Isrc/$(1) -c -o $$@ $$<

$$(B)/$(1)/%.o: src/$(1)/%.c
	@mkdir -p $$(dir $$@)
	$$(CC) $$(CFLAGS) -Isrc/$(1) -c -o $$@ $$<

$$(O)/$(1).gadget: $$($(1)_OBJECTS)
	@mkdir -p $$(dir $$@)
	$$(CC) -m68000 -msoft-float -nostartfiles -nostdlib -o $$(B)/$(1)/$(1).gadget.debug $$($(1)_OBJECTS) $$(LIBS)
	$$(STRIP) -o $$@ $$(B)/$(1)/$(1).gadget.debug
endef
$(foreach c,$(CLASSES),$(eval $(call CLASS_RULES,$(c))))

# The example program, an ordinary program with libnix
DEPS += $(B)/GadgetDemo.d
$(B)/GadgetDemo.o: demo/GadgetDemo.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -noixemul -c -o $@ $<

$(O)/GadgetDemo: $(B)/GadgetDemo.o
	@mkdir -p $(dir $@)
	$(CC) -m68000 -msoft-float -noixemul -Wl,-u,___stkinit -o $(B)/GadgetDemo.debug $<
	$(STRIP) -o $@ $(B)/GadgetDemo.debug

# Host tests of the portable code
check: $(B)/test_dirtree_sort
	$(B)/test_dirtree_sort

$(B)/test_dirtree_sort: src/dirtree/dirtree_sort.c tests/test_dirtree_sort.c src/dirtree/dirtree_sort.h
	@mkdir -p $(B)
	$(HOST_CC) $(HOST_CFLAGS) -Isrc/dirtree -o $@ src/dirtree/dirtree_sort.c tests/test_dirtree_sort.c

# The headers made from sfd/ are in git; run this after changing an .sfd file.
headers:
	@for c in $(CLASSES); do \
		$(SFDC) --mode=clib --target=m68k-amigaos --output=include/clib/$${c}_protos.h sfd/$${c}_lib.sfd && \
		$(SFDC) --mode=macros --target=m68k-amigaos --output=include/inline/$$c.h sfd/$${c}_lib.sfd && \
		$(SFDC) --mode=proto --target=m68k-amigaos --output=include/proto/$$c.h sfd/$${c}_lib.sfd || exit 1; done

# Documentation, not part of "all" (Doxygen on the host; fails on a missing
# or wrong comment): "docs" covers all sources, "docs-<class>" the public
# header as HTML, "guide-<class>" as AmigaGuide. The sfdc output is left out.
include $(DEVKIT)/make/docs.mk
VERSION_OF = $(shell sed -n 's/^\*\*  $$VER: $(1)\.h \([0-9.]*\) .*/\1/p' include/gadgets/$(1).h)
DATE_OF = $(shell sed -n 's/^\*\*  $$VER: $(1)\.h [0-9.]* \((.*)\).*/\1/p' include/gadgets/$(1).h)
$(eval $(call DOXYGEN_DOCS,docs,ReAction Gadgets,,$(wildcard src/*/*.c src/*/*.h include/gadgets/*.h tests/*.c demo/*.c),$(B)/docs/all))
$(foreach c,$(CLASSES),$(eval $(call DOXYGEN_DOCS,docs-$(c),$(c).gadget,$(call VERSION_OF,$(c)),include/gadgets/$(c).h,$(B)/docs/$(c))))
$(foreach c,$(CLASSES),$(eval $(call DOXYGEN_GUIDE,guide-$(c),$(c).gadget,$(call VERSION_OF,$(c)) $(call DATE_OF,$(c)),include/gadgets/$(c).h,$(B)/$(c).guide)))

# Sample icons of the generated sets (icons/)
icons:
	python3 tools/mkicons.py

# The Aminet archive dist/ReActionGadgets.lha; the references need Doxygen
dist: all $(foreach c,$(CLASSES),guide-$(c))
	python3 tools/mkdist.py

clean:
	rm -rf $(B) $(O)

-include $(DEPS)
