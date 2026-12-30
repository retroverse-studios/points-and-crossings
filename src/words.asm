; Bank 15: everything that is written in words, and the title page.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "macros.inc"
    include "shared.inc"
    include "settings.inc"
    IF * > ROW_AT
    ERR
    ENDIF
    ORG ROW_AT              ; where ToTrack goes, in every bank
    jmp TitleWait
    include "words.inc"
    include "title.inc"
    include "strips.inc"
    include "title_tables.inc"
    ECHO "Words bank free:", [STUBS - *]d
    include "switches.inc"
