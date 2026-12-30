; Bank 15: everything that is written in words.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "macros.inc"
    include "words.inc"
    ORG ROW_AT              ; ToTrack comes here, with this bank's number
    include "how.inc"
    include "strips.inc"
    include "how_pic.inc"
    include "code.inc"
    ECHO "Words bank free:", [STUBS - *]d
    include "switches.inc"
