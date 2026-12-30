; The track: 65 rows of two lines. The Makefile makes three of this, with 1, 2 and
; 3 in place of every @: which track missile 1 draws.

; The first line of a row. The ground's colour, one colour for player 0 and
; missile 0, a second one once the beam has passed the first of them, and the
; three nudges. {1} is 1 on the line after player 1 has been moved, to end
; that move.
    MAC LINE_A@
    sta WSYNC
    sta HMOVE               ; 3
    lda BANDR,y
    sta COLUBK              ; 10
    lda (colA),y
    sta COLUP0              ; 18
    lda (colB),y
    tax                     ; 25
    lda (turnPtr),y         ; 30
    IF {1}
    sta HMCLR
    ENDIF
    IF @ = 2
    sta HMM1                ; 33
    ELSE
    sta HMBL                ; 33
    ENDIF
    sta tmp
    clc
    adc LeftOut,y
    IF @ = 1
    sta HMM1                ; 45
    lda tmp
    clc
    stx COLUP0              ; 53: dot 91, where a runner in the middle ends
    adc RightOut,y
    sta HMM0                ; 60
    ELSE
    sta HMM0
    stx COLUP0              ; 48: dot 76, where a runner in the middle starts
    lda tmp
    clc
    adc RightOut,y
    IF @ = 2
    sta HMBL
    ELSE
    sta HMM1                ; 60
    ENDIF
    ENDIF
    lda (runPtr),y
    tax                     ; 67
    ENDM

TrackCode@ SUBROUTINE
    ; Row@ has to start a page, and these two have to be just before it.
NEAR@ = 33
    ORG ROW_AT@ - NEAR@
Near@
TrackDone@
    sta WSYNC
    lda #0
    sta COLUBK
    sta ENAM0
    sta ENAM1
    sta ENABL
    sta GRP0
    sta GRP1
    jmp ToStrip
Blank@
    lda #0
    sta GRP1
    lda warn
    sta COLUP1
    ldx #2
    nop
    jmp Shown@
    IF * - Near@ != NEAR@
    ECHO "NEAR@ should be", [* - Near@]d
    ERR
    ENDIF

    ; The track: 65 rows of two lines.
Row@
    LINE_A@ 0
    sta WSYNC
    sta HMOVE               ; 3
    stx GRP0                ; 6: player 1's new row shows now too
    lda (colA),y
    sta COLUP0              ; 14
    cpy top
    bcs Blank@
    lda (picPtr),y
    sta GRP1
    lda (picCol),y
    sta COLUP1              ; 35
    ldx railOn
Shown@
    IF @ = 1
    lda (colB),y
    stx ENAM0
    sta HMCLR
    dey
    sta COLUP0              ; 54 after a thing's row, 55 after a blank one
    ELSE
    lda (colB),y
    sta COLUP0              ; 46 after a thing's row, 47 after a blank one
    stx ENAM0
    sta HMCLR
    dey
    ENDIF
    bmi TrackDone@
    cpy end
    bne Row@
    SAMEPAGE Row@
    ; The thing above is finished. Is there another?
    lda #0
    sta top
    ldx event
    bmi Row@                 ; 75 at the next line
    SAMEPAGE Row@
Another@                     ; three rows to move player 1 and make it ready
    LINE_A@ 0
    MOVE_P1
    LINE_A@ 1
    sta WSYNC
    sta HMOVE
    stx GRP0
    lda (colA),y
    sta COLUP0              ; 14
    ldx event
    lda LISTR+L_PTR,x
    sta picPtr
    sta picCol
    lda LISTR+L_SIZE,x
    sta NUSIZ1              ; 34
    IF @ = 1
    lda LISTR+L_END,x
    sta end
    lda LISTR+L_PAGE2,x
    sta picCol+1
    lda (colB),y
    sta COLUP0              ; 56
    ELSE
    lda (colB),y
    sta COLUP0              ; 42
    lda LISTR+L_END,x
    sta end
    lda LISTR+L_PAGE2,x
    sta picCol+1
    ENDIF
    lda fine                ; still this one's
    sta railOn
    lda warn
    sta COLUP1
    sta HMCLR
    dey                     ; 73, and not one more
    LINE_A@ 0
    sta WSYNC
    sta HMOVE
    stx GRP0
    lda (colA),y
    sta COLUP0              ; 14
    ldx event
    lda LISTR+L_DELAY-1,x
    sta delay
    lda LISTR+L_FINE-1,x
    sta fine                ; 31
    lda LISTR+L_PAGE,x
    sta picPtr+1
    IF @ = 1
    lda LISTR+L_TOP,x
    sta top
    lda (colB),y
    sta COLUP0              ; 53
    ELSE
    lda (colB),y
    sta COLUP0              ; 46
    lda LISTR+L_TOP,x
    sta top
    ENDIF
    dec event
    lda #2
    sta ENAM0               ; the left rail again
    sta HMCLR
    dey                     ; 68
    jmp Row@
