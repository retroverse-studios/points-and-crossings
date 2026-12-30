; Points & Crossings: the test cartridge. Bank 0, which runs the game.
; 16K, four banks, with a Superchip (128 bytes more memory). NTSC.
; Banks 1, 2 and 3 draw the picture, each in its own way: see picture.asm.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"
    include "picture_addresses.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "game.inc"
    include "bank0.inc"
    ECHO "Bank 0 free:", [$FFE0 - *]d
    include "switches.inc"
