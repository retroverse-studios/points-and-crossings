# Points & Crossings, the test cartridge.
#   make        builds build/points.bin
#   make run    plays it in Stella
#   make -j8 test   plays it with a program, and checks it

ROM      := build/points.bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: $(ROM)

.SECONDARY:

$(GEN)/bank0.inc: tools/tables.py
	python3 tools/tables.py $(GEN)

INCLUDES := -Isrc -I$(GEN) -I$(DASM_INC)
SHARED   := src/memory.inc src/switches.inc $(GEN)/bank0.inc

# The three ways of drawing. They hold the same tables at the same addresses.
build/picture%.bin: src/picture.asm src/picture.inc $(SHARED)
	dasm src/picture.asm -DRAILS=$* $(INCLUDES) -f3 -v0 -o$@ -lbuild/picture$*.lst -sbuild/picture$*.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

# The game needs to know where some of those tables are.
$(GEN)/picture_addresses.inc: build/picture1.bin build/picture2.bin build/picture3.bin tools/addresses.py
	python3 tools/addresses.py $@

build/game.bin: src/main.asm src/game.inc $(SHARED) $(GEN)/picture_addresses.inc
	dasm src/main.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/points.lst -sbuild/points.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

$(ROM): build/game.bin build/picture1.bin build/picture2.bin build/picture3.bin
	cat $^ > $@

run: $(ROM)
	@echo "Space or F2 starts (Fn+F2 on a Mac laptop). Left and right change track. Up or space jumps."
	stella -bs F6SC $(ROM)

# The parts do not depend on each other, so they can run side by side.
PARTS := meet rails-1 rails-2 rails-3 things colours slow-1 slow-2 player-1 player-2 player-3 player-4 chance-1 chance-2 chance-3 chance-4
test: $(PARTS:%=test-%)
test-%: $(ROM)
	@node tests/play.mjs $(subst -, ,$*)

.PHONY: all run test
.DELETE_ON_ERROR:
