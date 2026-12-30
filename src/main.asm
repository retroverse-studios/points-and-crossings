; Points & Crossings: the test cartridge. Bank 0, which runs the game.
; 64K, sixteen banks, with a Superchip (128 bytes more memory). NTSC.
; The other banks draw: see switches.inc.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "game.inc"
    include "bank0.inc"
    ECHO "Bank 0 free:", [STUBS - *]d
    include "switches.inc"
