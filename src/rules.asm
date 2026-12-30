; Bank 14: the rules, and the sounds.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "rules.inc"
    include "shared.inc"
    include "settings.inc"
    ECHO "Rules bank free:", [STUBS - *]d
    include "switches.inc"
