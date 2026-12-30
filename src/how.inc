; HOW TO PLAY: the rules on one page, and behind them a QR code that opens the
; manual on a phone. Both are pictures in the cartridge, made by tools/how.py.
;
; The page is 96 dots by 80 rows, which is twice as wide as the six pictures of
; the score. Each row takes two lines: the even strips of 8 dots on the first, and
; the odd ones, 8 dots to the right, on the second. It never flickers.
CODE_LINES = 6              ; the height of one of the code's squares
CODE_QUIET = 15             ; white lines above and below it
PAGE_ABOVE = 20

HowPage SUBROUTINE
    lda #0
    sta WSYNC
    sta VBLANK
    sta COLUBK
    sta REFP0
    sta VDELP0
    sta VDELP1
    sta PF0
    sta PF1
    sta PF2
    sta CTRLPF
    ldx again
    beq .rules
    jmp Code
.rules
    lda #6                  ; three of each, 32 dots apart
    sta NUSIZ0
    sta NUSIZ1
    ldx #PAGE_ABOVE
.above
    sta WSYNC
    dex
    bne .above
    lda #$80
    sta HMP0
    sta HMP1
    ldy #79
    lda HowInk,y            ; the first row's, before its own time
    sta COLUP0
    sta COLUP1
    jmp PageRow

    ALIGN 64
PageRow
    sta WSYNC               ; ---- the even strips
    lda How0,y
    sta GRP0                ; 7
    lda How2,y
    sta GRP1                ; 14
    ldx How8,y              ; 18
    jsr .return             ; 30
    bit frame               ; 33
    lda How4,y
    sta GRP0                ; 40
    lda How6,y
    sta GRP1                ; 47
    stx GRP0                ; 50
    lda How10,y
    sta GRP1                ; 57
    lda #$80
    sta HMP0
    sta HMP1                ; 65
    nop
    nop                     ; 69
    sta WSYNC               ; ---- 8 dots to the right, the odd strips
    sta HMOVE               ; 3
    lda How1,y
    sta GRP0                ; 10
    lda How3,y
    sta GRP1                ; 17
    ldx How9,y              ; 21
    lda HowInk,y
    sta COLUP0
    sta COLUP1              ; 31: before either begins
    bit frame
    nop                     ; 36
    lda How5,y
    sta GRP0                ; 43
    lda How7,y
    sta GRP1                ; 50
    stx GRP0                ; 53
    lda How11,y
    sta GRP1                ; 60
    lda #0
    sta HMP0
    sta HMP1                ; 68
    dey                     ; 70
    sta HMOVE               ; 73: as late as this, no nudge is 8 dots to the left
    bpl PageRow+2              ; 76, which is the next line's 0
    SAMEPAGE PageRow
    lda #0
    sta GRP0
    sta GRP1
    ldx #PAGE_BELOW
.below
    sta WSYNC
    dex
    bne .below
HowDone
    sta WSYNC
    lda #2
    sta VBLANK
    lda #0
    sta COLUBK
    jmp ToGame
.return
    rts
PAGE_BELOW = 8
    IF * > ROW_AT1+256
    ECHO "HOW TO PLAY is too long by", [* - ROW_AT1 - 256]d
    ERR
    ENDIF
