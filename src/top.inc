; The top of the picture: the score, the sky, the town and the horizon. Then the
; track, which is drawn by another bank.

XFIX = -13                  ; where the runner's placing routine really lands

Top SUBROUTINE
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
    lda bolt                ; the score is gold, and flashes white with the bolt
    beq .gold
    lda frame
    and #4
    beq .gold
    lda #$10
.gold
    eor #$1E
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
    ldx look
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
    sta fine                ; and in its low half, whether its rail shows
    sta railOn
    lda LISTR+L_TOP,x
    sta top
    lda LISTR+L_END,x
    sta end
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
    lda LISTR+L_PAGE,x
    sta picPtr+1
    lda LISTR+L_PAGE2,x
    sta picCol+1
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
    ldx bank
    jmp ToTrack

; The strip under the track, on black: stars, or words. Six pictures side by
; side, as the score is.
Strip SUBROUTINE
    sta WSYNC
    ldx strip
    lda StripInk,x
    sta COLUP0
    sta COLUP1              ; 13
    lda #0
    sta REFP0
    lda #3
    sta NUSIZ0
    sta NUSIZ1              ; 26
    lda #1
    sta VDELP0
    sta VDELP1              ; 34
    nop
    nop
    sta RESP0               ; 41
    sta RESP1               ; 9 dots on, and it should be 8
    lda #$10
    sta HMP1
    txa
    asl
    asl
    asl
    ora #7
    tay                     ; its top row
    lda #0
    sta HMP0
    sta HMM0
    sta HMM1
    sta HMBL                ; 73
    sta WSYNC
    sta HMOVE
    tya
    and #$F8
    sta tmp2                ; its bottom row
StripRow
    sty tmp
    sta WSYNC
    lda Strip0,y
    sta GRP0                ; 7: waits for the next write to player 1
    lda Strip1,y
    sta GRP1
    lda Strip2,y
    sta GRP0                ; 21
    lda Strip3,y
    sta delay
    ldx Strip4,y
    lda Strip5,y
    tay                     ; 38
    lda delay
    nop
    sta GRP1                ; 46
    stx GRP0
    sty GRP1
    sta GRP0                ; 55
    ldy tmp
    dey
    cpy tmp2
    bpl StripRow
    SAMEPAGE StripRow
    sta WSYNC
    lda #2
    sta VBLANK
    lda #0
    sta GRP0
    sta GRP1
    sta GRP0
    sta VDELP0
    sta VDELP1
    jmp ToGame

TownRow
    .byte 12,12,12,12,12,12, 6,6,6,6,6,6, 0,0,0,0,0,0
