; The track: three times over, for each place.
;
; Missile 1 has the colour of player 1, which draws the trains and coins. So
; missile 1 should draw the rail that the train is on, where it is hidden or
; meant to be seen: it flashes as a warning. RAILS says which that is.
;
;   RAILS     missile 1   the ball   missile 0
;   1         left        middle     right
;   2         middle      right      left
;   3         right       middle     left
;
; The tables are at the same addresses in all of these banks.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "spread.inc"
    include "macros.inc"
    include "track.inc"
    IF * > TURN_AT
    ECHO "The drawing code is too long by", [* - TURN_AT]d
    ERR
    ENDIF
    ORG TURN_AT
    include "bends.inc"
    IF PLACE = 0
    include "place0.inc"
    ENDIF
    IF PLACE = 1
    include "place1.inc"
    ENDIF
    IF PLACE = 2
    include "place2.inc"
    ENDIF
    IF PLACE = 3
    include "place3.inc"
    ENDIF
    include "switches.inc"
