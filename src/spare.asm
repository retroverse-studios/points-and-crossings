; A bank with nothing in it but the way back to the game.
    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"
    SEG CODE
    ORG $F000
    ds 256,0
    include "switches.inc"
