; The QR code behind HOW TO PLAY. It never changes, so its squares are in the
; cartridge, drawn with the playfield. Black on white, as a phone expects.
Code SUBROUTINE
    ldx #CODE_QUIET
    lda #$0E
    sta WSYNC
    sta COLUBK
    lda #0
    sta COLUPF
.above
    sta WSYNC
    dex
    bne .above
    ldy #CODE_N-1
.square
    ldx #CODE_LINES
.line
    sta WSYNC
    lda HowCode,y
    sta PF0                 ; 7
    lda HowCode+CODE_N,y
    sta PF1                 ; 14
    lda HowCode+CODE_N*2,y
    sta PF2                 ; 21
    lda HowCode+CODE_N*3,y
    nop
    nop
    sta PF0                 ; 32: after the left side's has gone by
    lda HowCode+CODE_N*4,y
    bit frame
    sta PF1                 ; 42
    lda HowCode+CODE_N*5,y
    nop
    nop
    sta PF2                 ; 53
    dex
    bne .line               ; 58
    dey
    bpl .square             ; 62
    sta WSYNC
    lda #0
    sta PF0
    sta PF1
    sta PF2
    ldx #CODE_QUIET-1
.below
    sta WSYNC
    dex
    bne .below
    jmp HowDone
