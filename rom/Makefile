# Collateral, the game cartridge. `make` builds it, `make test` drives it
# beside the model, `make check` runs it in the atari-2600 checker.

NAME     := collateral
KIT      := ../kit
ROM      := build/$(NAME).bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := python3
SRC      := $(wildcard src/*.asm src/*.inc $(KIT)/src/*.inc)
TABLES   := $(GEN)/font.inc $(GEN)/dither.inc $(GEN)/map_const.inc $(GEN)/title_pic.inc \
            $(GEN)/pics.inc $(GEN)/deck_const.inc $(GEN)/sable_tables.inc
SLICES   := 64
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: $(ROM)

$(GEN)/font.inc: tools/font.py $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) tools/font.py $@
$(GEN)/dither.inc: $(KIT)/tools/make_dither.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_dither.py $@
$(GEN)/map_const.inc: tools/map.py ../model/game.py ../model/places.py ../tools/mock_screens.py
	@mkdir -p $(GEN)
	$(PY) tools/map.py $(GEN)

$(GEN)/title_pic.inc: tools/title.py tools/zones.py
	@mkdir -p $(GEN)
	$(PY) tools/title.py $(GEN)

$(GEN)/sable_tables.inc: tools/sable.py ../model/sable.py ../model/places.py
	@mkdir -p $(GEN)
	$(PY) tools/sable.py $(GEN)

$(GEN)/pics.inc: tools/pics.py tools/zones.py
	@mkdir -p $(GEN)
	$(PY) tools/pics.py $(GEN)

# The deck: packed for the cartridge, and proved by playing the model
# (tools/deck.py --check). The proof takes a minute; it runs when the deck
# or the model changes.
$(GEN)/deck_const.inc: tools/deck.py tools/font.py tools/map.py tools/pics.py ../deck/deck.toml $(wildcard ../model/*.py)
	@mkdir -p $(GEN)
	$(PY) tools/deck.py $(GEN)
	$(PY) tools/deck.py --check 300

$(ROM): $(SRC) $(TABLES)
	dasm src/main.asm -Isrc -I$(KIT)/src -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	@size=$$(wc -c < $@); want=$$(( $(SLICES) * 2048 )); if [ $$size -ne $$want ]; then echo "FAIL: ROM is $$size bytes, not $$want"; exit 1; fi

test: $(ROM)
	$(PY) tests/test_polish.py
	$(PY) tests/test_game.py

check: $(ROM)
	$(CHECK) $(ROM) --cart 3E --frames 300 --tap fire@20 --tap right@200 --shots 150,199,299

.PHONY: all test check
