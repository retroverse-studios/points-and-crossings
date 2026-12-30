# Points & Crossings, the test cartridge.
#   make        builds build/points.bin
#   make run    plays it in Stella
#   make -j8 test   plays it with a program, and checks it
#   make site   makes the web page's pictures, prints and documents
#   make page   plays the cartridge on the web page

ROM      := build/points.bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600

all: $(ROM)

.SECONDARY:

$(GEN)/bank0.inc: tools/tables.py tools/how.py tools/qr.py tools/report.py
	python3 tools/tables.py $(GEN)

INCLUDES := -Isrc -I$(GEN) -I$(DASM_INC)
SHARED   := src/memory.inc src/switches.inc $(GEN)/bank0.inc

TRACKS   := $(foreach p,0 1 2 3 4,$(foreach h,0 1,build/track$(p)$(h).bin))

# The track: a place, and which of its two banks. Its drawing code comes in three ways.
$(GEN)/track%.inc: src/track.inc $(GEN)/bank0.inc
	sed 's/@/$*/g' $< > $@

build/track%.bin: src/track.asm src/macros.inc $(GEN)/track1.inc $(GEN)/track2.inc $(GEN)/track3.inc $(SHARED)
	@n=$*; set -x; dasm src/track.asm -DPLACE=$${n%?} -DHALF=$${n#?} $(INCLUDES) -f3 -v0 -o$@ -lbuild/track$*.lst -sbuild/track$*.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/sky.bin: src/sky.asm src/top.inc src/macros.inc $(SHARED)
	dasm src/sky.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/sky.lst -sbuild/sky.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/ground.bin: src/ground.asm $(SHARED)
	dasm src/ground.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/ground.lst -sbuild/ground.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/report.bin: src/report.asm src/report.inc src/macros.inc $(SHARED)
	dasm src/report.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/report.lst -sbuild/report.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/rules.bin: src/rules.asm src/rules.inc src/shared.inc src/settings.inc $(SHARED)
	dasm src/rules.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/rules.lst -sbuild/rules.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/words.bin: src/words.asm src/words.inc src/how.inc src/code.inc src/macros.inc $(SHARED)
	dasm src/words.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/words.lst -sbuild/words.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

build/game.bin: src/main.asm src/game.inc src/shared.inc $(SHARED)
	dasm src/main.asm $(INCLUDES) -f3 -v0 -o$@ -lbuild/points.lst -sbuild/points.sym
	@size=$$(wc -c < $@); if [ $$size -ne 4096 ]; then echo "FAIL: $@ is $$size bytes, not 4096"; exit 1; fi

BANKS := build/game.bin build/sky.bin $(TRACKS) build/ground.bin build/report.bin build/rules.bin build/words.bin
$(ROM): $(BANKS)
	cat $(BANKS) > $@

run: $(ROM)
	@echo "Space or F2 starts (Fn+F2 on a Mac laptop). Left and right change track. Up or space jumps."
	stella -bs EFSC $(ROM)

# The parts do not depend on each other, so they can run side by side.
PARTS := meet time-1 time-2 time-3 title how demo-1 demo-2 demo-3 demo-4 demo-5 laps contrast stars report-0 report-1 report-2 report-3 bolt coins patterns ramps-1 ramps-2 ramps-3 rails-1 rails-2 rails-3 things-0 things-1 things-2 things-3 things-4 colours-0 colours-1 colours-2 colours-3 colours-4 places-0 places-1 places-2 places-3 places-4 slow-1 slow-2 slow-3 slow-4 slow-5 slow-6 player-1 player-2 player-3 player-4 player-5 player-6 chance-1 chance-2 chance-3 chance-4
test: $(PARTS:%=test-%)
test-%: $(ROM)
	@node tests/play.mjs $(subst -, ,$*)

# Everything the web page shows. Needs ../landing-kit, Chrome, pdftoppm and Pillow.
site: $(ROM)
	cp $(ROM) site/points-and-crossings.bin
	node tools/shots.mjs
	python3 tools/posters.py site/print
	python3 tools/compose_print.py site/print
	node ../landing-kit/pages.mjs
	node ../landing-kit/pages.mjs check

# Plays the cartridge on the web page. Needs Chrome, and ../trailerwright.
page:
	node tests/page.mjs

.PHONY: all run test site page
.DELETE_ON_ERROR:
