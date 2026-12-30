; Points & Crossings: the test cartridge. Bank 0, which runs the game.
; 32K, eight banks, with a Superchip (128 bytes more memory). NTSC.
; The other banks draw the picture and colour the ground: see switches.inc.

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
    ECHO "Bank 0 free:", [$FFD4 - *]d
    include "switches.inc"
