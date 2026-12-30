; The picture: 192 lines.

XFIX = -13                  ; where the runner's placing routine really lands

    MAC SAMEPAGE                ; a loop that must not cross a page
    IF >{1} != >*
        ECHO "Loop crosses a page:", {1}
        ERR
    ENDIF
    ENDM

; The first line of a row. The ground's colour, one colour for player 0 and
; missile 0, a second one once the beam has passed the first of them, and the
; three nudges. {1} is 1 on the line after player 1 has been moved, to end
; that move.
    MAC LINE_A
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
    IF RAILS = 2
    sta HMM1                ; 33
    ELSE
    sta HMBL                ; 33
    ENDIF
    sta tmp
    clc
    adc LeftOut,y
    IF RAILS = 1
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
    IF RAILS = 2
    sta HMBL
    ELSE
    sta HMM1                ; 60
    ENDIF
    ENDIF
    lda (runPtr),y
    tax                     ; 67
    ENDM

; The second line, when player 1 is being moved. The place is a wait in steps
; of 15 dots, and then a nudge. A wait of 0 is for the far left.
    MAC MOVE_P1
    sta WSYNC
    sta HMOVE               ; 3
    lda #0
    sta GRP1
    stx GRP0                ; 11
    lda (colA),y
    sta COLUP0              ; 19
    ldx delay               ; 22
    bne .far
    sta HMCLR               ; 27
    sta RESP1               ; 30
    lda fine
    sta HMP1
    dey
    jmp .done
.far
    sta HMCLR               ; 28
.wait
    dex
    bne .wait
    IF >.wait != >*
    ERR
    ENDIF
    sta RESP1               ; 30 + 5 x delay, so 15 dots a step
    lda fine
    sta HMP1
    dey                     ; 73 at the furthest
.done
    ENDM

Picture SUBROUTINE
    ; Coins and distance: 14 lines on black.
    lda #0
    sta WSYNC
    sta VBLANK              ; line 1
    sta COLUBK
    lda #1
    sta VDELP0
    sta VDELP1
    lda #3
    sta NUSIZ0
    sta NUSIZ1
    lda #$1E
    sta COLUP0
    sta COLUP1
    sta WSYNC
    sta WSYNC
    sta WSYNC               ; line 4 begins
    lda #7
    sta tmp2
ScoreRow
    ldy tmp2
    lda (digit),y
    sta GRP0                ; waits for the next write to player 1
    sta WSYNC
    lda (digit+2),y
    sta GRP1
    lda (digit+4),y
    sta GRP0                ; 16
    lda (digit+6),y
    sta tmp                 ; 24
    lda (digit+8),y
    tax
    lda (digit+10),y
    tay
    lda tmp                 ; 41
    sta GRP1
    stx GRP0
    sty GRP1
    sta GRP0                ; 53
    dec tmp2
    bpl ScoreRow
    SAMEPAGE ScoreRow
    sta WSYNC
    lda #0
    sta GRP1
    sta GRP0
    sta GRP1
    sta VDELP0              ; the runner is not delayed, things are
    lda mirror
    sta REFP0
    lda #RAIL
    sta COLUP0
    sta COLUP1
    sta WSYNC               ; line 14

    ; The sky. Every line has an HMOVE, so the black edge on the left is even.
    ldx night
    lda SkyLo,x
    sta skyPtr
    lda SkyHi,x
    sta skyPtr+1
    lda SkyInk,x
    sta COLUPF
    ldy #SKY_LINES-1
    lda #$15                ; the runner is double width, the rail 2 dots
    sta NUSIZ0
    lda (skyPtr),y
    tax
    ; Put the runner in place.
    sta WSYNC
    sta HMOVE
    stx COLUBK
    lda #0
    sta HMP0
    dey
    lda runX
    clc
    adc #<XFIX
    sec
    sta WSYNC
    sta HMOVE
    dey
    nop
.div
    sbc #15
    bcs .div
    IF >.div != >*
    ERR
    ENDIF
    eor #7
    asl
    asl
    asl
    asl
    sta HMP0
    sta RESP0
    sta WSYNC
    sta HMOVE
    dey
    ; What is on the track, furthest first. Take the first one.
    lda #0
    sta delay
    ldx event
    bmi .none
    lda LISTR+L_DELAY,x
    sta delay
    lda LISTR+L_FINE,x
    sta fine
    lda LISTR+L_TOP,x
    sta top
    lda LISTR+L_END,x
    sta end
    lda LISTR+L_RAIL,x
    sta railOn
.none
    nop                     ; no change to a nudge within 24 cycles of HMOVE
    nop
    nop
    nop
    nop
    sta HMCLR
    sta WSYNC
    sta HMOVE
    dey
    lda #$10
    sta NUSIZ1
    ldx event
    bmi .none2
    lda LISTR+L_SIZE,x
    sta NUSIZ1
    lda LISTR+L_PTR,x
    sta picPtr
    sta picCol
.none2
    ldx #0
    MOVE_P1
    sta WSYNC
    sta HMOVE
    dey
    ldx event
    bmi .none3
    dec event
    dex
    bmi .none3
    lda LISTR+L_DELAY,x
    sta delay
    lda LISTR+L_FINE,x
    sta fine
.none3
    lda #0                  ; more than 24 cycles after the HMOVE in every case
    nop
    nop
    nop
    nop
    nop
    nop
    sta HMP1
Sky
    sta WSYNC
    sta HMOVE
    lda (skyPtr),y
    sta COLUBK
    dey
    cpy #18
    bcs Sky

    ; The skyline: 18 lines, three rows of blocks.
Town
    sta WSYNC
    sta HMOVE
    lda (skyPtr),y          ; 8
    sta COLUBK
    ldx TownRow,y           ; 15
    lda skyline,x
    sta PF0                 ; 22
    lda skyline+1,x
    sta PF1
    lda skyline+2,x
    sta PF2                 ; 36
    lda skyline+3,x
    sta PF0                 ; 43
    lda skyline+4,x
    sta PF1
    lda skyline+5,x
    sta PF2                 ; 57
    dey
    bpl Town

    ; The horizon: one line.
    sta WSYNC
    sta HMOVE
    lda #0
    sta PF0
    sta PF1
    sta PF2
    lda BANDR+64
    sta COLUBK
    lda #RAIL
    sta COLUPF
    lda #2
    sta ENAM0
    sta ENAM1
    sta ENABL
    lda warn
    sta COLUP1
    lda #$10                ; the ball is two dots wide too
    sta CTRLPF
    ldy #64
    jmp Row
    ; Row has to start a page, and these two have to be just before it.
NEAR = 43
    ds [256 - <[* + NEAR]] & 255,0
Near
TrackDone
    sta WSYNC
    lda #2
    sta VBLANK
    lda #0
    sta REFP0
    sta ENAM0
    sta ENAM1
    sta ENABL
    sta GRP0
    sta GRP1
    sta GRP0
    sta COLUBK
    sta VDELP1
    jmp ToGame
Blank
    lda #0
    sta GRP1
    lda warn
    sta COLUP1
    ldx #2
    nop
    jmp Shown
    IF * - Near != NEAR
    ECHO "NEAR should be", [* - Near]d
    ERR
    ENDIF

    ; The track: 65 rows of two lines.
Row
    LINE_A 0
    sta WSYNC
    sta HMOVE               ; 3
    stx GRP0                ; 6: player 1's new row shows now too
    lda (colA),y
    sta COLUP0              ; 14
    cpy top
    bcs Blank
    lda (picPtr),y
    sta GRP1
    lda (picCol),y
    sta COLUP1              ; 35
    ldx railOn
Shown
    IF RAILS = 1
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
    bmi TrackDone
    cpy end
    bne Row
    SAMEPAGE Row
    ; The thing above is finished. Is there another?
    lda #0
    sta top
    ldx event
    bmi Row                 ; 75 at the next line
    SAMEPAGE Row
Another                     ; three rows to move player 1 and make it ready
    LINE_A 0
    MOVE_P1
    LINE_A 1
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
    IF RAILS = 1
    lda LISTR+L_END,x
    sta end
    nop
    lda (colB),y
    sta COLUP0              ; 51
    ELSE
    nop
    lda (colB),y
    sta COLUP0              ; 44
    lda LISTR+L_END,x
    sta end
    ENDIF
    lda LISTR+L_RAIL,x
    sta railOn
    lda warn
    sta COLUP1
    sta HMCLR
    dey                     ; 69
    LINE_A 0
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
    lda LISTR+L_TOP,x
    pha
    lda (colB),y
    sta COLUP0              ; 48
    pla
    sta top
    dec event
    lda #2
    sta ENAM0               ; the left rail again
    sta HMCLR
    dey                     ; 70
    jmp Row

SkyLo   .byte <Sky0, <Sky1
SkyHi   .byte >Sky0, >Sky1
SkyInk  .byte $90, $02
TownRow
    .byte 12,12,12,12,12,12, 6,6,6,6,6,6, 0,0,0,0,0,0
