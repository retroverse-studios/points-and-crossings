; The picture: three times over, for each era.
;
; Missile 1 has the colour of player 1, which draws the trains and coins. So
; missile 1 should draw the rail that the train is on, where it is hidden or
; meant to be seen: it flashes as a warning. RAILS says which that is.
;
;   RAILS     missile 1   the ball   missile 0
;   1         left        middle     right
;   2         middle      right      left
;   3         right       middle     left

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "digits.inc"
    include "picture.inc"
    IF * > TABLES
    ECHO "The drawing code is too long by", [* - TABLES]d
    ERR
    ENDIF
    ORG TABLES              ; the same place in all three banks
    include "bends.inc"
    IF ERA = 0
    include "era0.inc"
    ELSE
    include "era1.inc"
    ENDIF
    ECHO "Picture", [ERA]d, [RAILS]d, "free:", [$FFD4 - *]d
    include "switches.inc"
