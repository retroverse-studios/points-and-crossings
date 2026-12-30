; Bank 13: the report at the end of a run.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "macros.inc"
    MAC KEEP                ; the next {1} bytes all in one page
    IF >. != >(. + {1} - 1)
    ALIGN 256
    ENDIF
    ENDM
    include "report_powers.inc"
    ORG ROW_AT1             ; ToTrack comes here, with this bank's number
    include "report.inc"
    include "report_tables.inc"
    ECHO "Report bank free:", [STUBS - *]d
    include "switches.inc"
