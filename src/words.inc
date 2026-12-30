; The strip under the track, on black: stars, or words. Six pictures side by
; side, as the score is.
Strip SUBROUTINE
    ldx strip
    lda StripInk,x
    jsr Words
    lda #2
    sta VBLANK
    jmp ToGame

; X = which words, A = their colour. It takes ten lines.
Words SUBROUTINE
    ldy #0
    sta WSYNC
    sta COLUP0
    sta COLUP1
    sty GRP1                ; whatever was at the bottom of the track
    sty.w GRP0              ; 13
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
    lda #0
    sta GRP0
    sta GRP1
    sta GRP0
    sta VDELP0
    sta VDELP1
    rts

