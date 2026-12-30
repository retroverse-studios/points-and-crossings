# Points & Crossings, the test cartridge.
#   make        builds build/points.bin
#   make run    plays it in Stella
#   make -j8 test   plays it with a program, and checks it

ROM      := build/points.bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: $(ROM)

$(GEN)/bank0.inc: tools/tables.py
	python3 tools/tables.py $(GEN)

$(ROM): $(wildcard src/*.asm src/*.inc) $(GEN)/bank0.inc
	dasm src/main.asm -Isrc -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/points.lst -sbuild/points.sym
	@size=$$(wc -c < $@); if [ $$size -ne 8192 ]; then echo "FAIL: the cartridge is $$size bytes, not 8192"; exit 1; fi

run: $(ROM)
	@echo "Space or F2 starts (Fn+F2 on a Mac laptop). Left and right change track. Up or space jumps."
	stella -bs F8SC $(ROM)

# The parts do not depend on each other, so they can run side by side.
PARTS := meet rails things player-1 player-2 player-3 player-4 chance-1 chance-2 chance-3 chance-4
test: $(PARTS:%=test-%)
test-%: $(ROM)
	@node tests/play.mjs $(subst -, ,$*)

.PHONY: all run test
.DELETE_ON_ERROR:
