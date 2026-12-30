; Bank 1: the top of the picture.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "digits.inc"
    include "macros.inc"
    include "top.inc"

    include "skies.inc"
    include "title_tables.inc"
    ECHO "Sky bank free:", [STUBS - *]d
    include "switches.inc"
