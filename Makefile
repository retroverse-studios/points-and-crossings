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

TRACKS   := $(foreach p,0 1 2 3,$(foreach r,1 2 3,build/track$(p)$(r).bin))

# The track: a place, and one of the three ways of drawing.
build/track%.bin: src/track.asm src/track.inc src/macros.inc $(SHARED)
	@n=$*; set -x; dasm src/track.asm -DPLACE=$${n%?} -DRAILS=$${n#?} $(INCLUDES) -f3 -v0 -o$@ -lbuild/track$*.lst -sbuild/track$*.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/sky.bin: src/sky.asm src/top.inc src/macros.inc $(SHARED)
	dasm src/sky.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/sky.lst -sbuild/sky.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/sounds.bin: src/sounds.asm $(SHARED)
	dasm src/sounds.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/sounds.lst -sbuild/sounds.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/spare.bin: src/spare.asm $(SHARED)
	dasm src/spare.asm $(INCLUDES) -f3 -v0 -o$@

build/game.bin: src/main.asm src/game.inc $(SHARED)
	dasm src/main.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/points.lst -sbuild/points.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

$(ROM): build/game.bin build/sky.bin $(TRACKS) build/sounds.bin build/spare.bin
	cat build/game.bin build/sky.bin $(TRACKS) build/sounds.bin build/spare.bin > $@

run: $(ROM)
	@echo "Space or F2 starts (Fn+F2 on a Mac laptop). Left and right change track. Up or space jumps."
	stella -bs EFSC $(ROM)

# The parts do not depend on each other, so they can run side by side.
PARTS := meet stars bolt coins patterns ramps-1 ramps-2 ramps-3 rails-1 rails-2 rails-3 things-0 things-1 things-2 things-3 colours-0 colours-1 colours-2 colours-3 places-0 places-1 places-2 places-3 menu slow-1 slow-2 slow-3 slow-4 player-1 player-2 player-3 player-4 chance-1 chance-2 chance-3 chance-4
test: $(PARTS:%=test-%)
test-%: $(ROM)
	@node tests/play.mjs $(subst -, ,$*)

.PHONY: all run test
.DELETE_ON_ERROR:
