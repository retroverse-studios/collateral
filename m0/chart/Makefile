# Test ROM 2 of the spec's M0: a colour a sector on the chart.
# `make` builds it; `make check` runs it in the atari-2600 checker.

NAME     := chart
KIT      := ../../kit
ROM      := build/$(NAME).bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := python3
SRC      := $(wildcard src/*.asm src/*.inc $(KIT)/src/*.inc)
TABLES   := $(GEN)/font.inc $(GEN)/dither.inc $(GEN)/squares.inc $(GEN)/ck_over.inc $(GEN)/title_pic.inc
SLICES   := 16
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: $(ROM)

$(GEN)/font.inc: $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_font.py $@
$(GEN)/dither.inc: $(KIT)/tools/make_dither.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_dither.py $@
$(GEN)/squares.inc: $(KIT)/tools/make_squares.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_squares.py $@
$(GEN)/ck_over.inc: tools/gen.py ../../tools/mock_screens.py
	$(PY) tools/gen.py $(GEN)

$(GEN)/title_pic.inc: tools/title.py
	@mkdir -p $(GEN)
	$(PY) tools/title.py $(GEN)

$(ROM): $(SRC) $(TABLES)
	dasm src/main.asm -Isrc -I$(KIT)/src -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	@size=$$(wc -c < $@); want=$$(( $(SLICES) * 2048 )); if [ $$size -ne $$want ]; then echo "FAIL: ROM is $$size bytes, not $$want"; exit 1; fi

check: $(ROM)
	$(CHECK) $(ROM) --cart 3E --frames 240 --tap fire@20 --tap fire@170 --shots 120,160,239

.PHONY: all check
