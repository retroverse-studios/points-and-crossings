; The track: two banks for each place, with the same pictures in both.
;
; Missile 1 has the colour of player 1, which draws the trains and coins. So
; missile 1 should draw the rail that the train is on, where it is hidden or
; meant to be seen: it flashes as a warning. RAILS says which that is, and each
; way has drawing code of its own.
;
;   RAILS     missile 1   the ball   missile 0
;   1         left        middle     right      in the first bank
;   2         middle      right      left       in the first bank
;   3         right       middle     left       in the second bank
;
; The tables are at the same addresses in all of these banks, and they fill every
; corner. tools/tables.py says where they go.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
    include "macros.inc"
    include "turns_a.inc"
    ORG BOLT_AT
    include "bolt.inc"
    IF HALF = 0
    include "track1.inc"
    ELSE
    include "track3.inc"
    ENDIF
    IF * > TURN_B
    ECHO "The drawing code is too long by", [* - TURN_B]d
    ERR
    ENDIF
    ORG TURN_B
    include "turns_b.inc"
    ORG BOLT_COLOURS_AT
    include "bolt_colours.inc"
    IF HALF = 0
    include "track2.inc"
    ENDIF
    IF * > TURN_C
    ECHO "The drawing code is too long by", [* - TURN_C]d
    ERR
    ENDIF
    ORG TURN_C
    include "turns_c.inc"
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
    IF PLACE = 4
    include "place4.inc"
    ENDIF
    include "switches.inc"
