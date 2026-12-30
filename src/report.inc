; The report of a run: a page of figures, and behind it a QR code that opens a
; longer one on a phone. The game counts, in the rules; tools/report.py says what
; the code holds, and makes the words and the tables.
;
; The page is six pictures of 8 dots side by side, as the strip is, ten times.
; Each row of dots takes two lines. Nothing flickers.
PAGE_TOP   = 2              ; empty lines above the words, and below
PAGE_END   = 1
ROWS_SHOWN = 10
ROWGAP     = 4              ; turns of the timer, which come to four lines, between two rows of words
SQUARE     = 6              ; the height of one of the code's squares
QUIET      = 15             ; white lines above and below it

    MAC DRAW_LINE           ; line {1} of a row's two
    sta WSYNC
    lda (rPtr+2),y
    sta GRP1                ; 8
    lda (rPtr+4),y
    sta GRP0                ; 16
    lda (rPtr+10),y
    sta rLast               ; 24
    lda (rPtr+8),y
    tax
    lda (rPtr+6),y
    ldy rLast               ; 39
    IF {1} == 1
    nop
    nop
    ELSE
    dec rLine
    ENDIF
    sta GRP1                ; 46 or 47: shows the third
    stx GRP0
    sty GRP1
    sta GRP0                ; 55 or 56
    ldy rLine
    ENDM

    MAC FIGURE              ; A = a figure: point {1} at its picture, or at none for a nought in front
    tax
    beq .nought
    lda #0
    sta rBlank
    beq .put
.nought
    ldx rBlank
.put
    lda FigureLo,x
    sta {1}
    ENDM

ReportPage SUBROUTINE
    lda #0
    sta WSYNC
    sta VBLANK
    sta COLUBK
    sta REFP0
    sta GRP0
    sta GRP1
    sta PF0
    sta PF1
    sta PF2
    sta CTRLPF
    ldx again
    beq .page
    jmp Code
.page
    sta HMM0
    sta HMM1
    sta HMBL
    sta rRow
    sta rZero
    lda #3
    sta NUSIZ0
    sta NUSIZ1              ; 50 or so
    lda #1
    sta WSYNC
    sta VDELP0
    sta VDELP1              ; 6
    lda #$F0                ; one to the right
    sta HMP0
    lda #0
    sta HMP1                ; 16
    ldx #4
.wait
    dex
    bne .wait               ; 37
    sta.w RESP0             ; 41
    sta RESP1
    sta WSYNC
    sta HMOVE
    lda #6                  ; however long this takes, the same number of lines
    sta TIM64T
    ; The figures that need some work first. The run's own are in tens already.
    lda rSave+12
    lsr
    lsr
    lsr
    lsr
    sta rCoins              ; the hundreds of the coins
    lda rSave+17
    and #15
    tax
    dex                     ; one crash had no star to use
    txa
    jsr .tens
    sta rStars
    lda rSave+13
    jsr .tens
    sta rBolts
    lda rSave+14
    jsr .tens
    sed
    clc
    adc rSave+15
    cld
    sta rRamps
    ; What it was: three for each place.
    lda rSave+17
    lsr
    lsr
    lsr
    lsr
    clc
    adc place
    adc place
    adc place
    tax
    lda NameOf-1,x
    sta rName
    ldx #T_RUN              ; by turns: the button, and the stick
    bit frame
    bpl .run
    ldx #T_CODE
.run
    stx rName+1
    lda #10
    sta rBlank
    lda distHi
    lsr
    lsr
    lsr
    lsr
    FIGURE rFar
    lda distHi
    and #15
    FIGURE rFar+1
    lda distLo
    lsr
    lsr
    lsr
    lsr
    FIGURE rFar+2
    lda distLo
    and #15
    tax
    lda FigureLo,x
    sta rFar+3
.ready
    lda INTIM
    bne .ready
    ldx #PAGE_TOP
.above
    sta WSYNC
    dex
    bne .above
.row
    ; Four lines to get a row's pictures, from here.
    sta WSYNC
    lda #ROWGAP
    sta TIM64T
    ldx rRow
    lda RowInk,x
    sta COLUP0
    sta COLUP1
    lda RowText,x
    bpl .fixed
    and #1
    tay
    lda rName,y
.fixed
    tay
    lda TextLo,y
    sta rPtr
    clc
    adc #7
    sta rPtr+2
    adc #7
    sta rPtr+4
    dex
    cpx #6
    bcc .figures
    clc
    adc #7
    sta rPtr+6
    adc #7
    sta rPtr+8
    adc #7
    sta rPtr+10
    lda TextHi,y
    sta rPtr+1
    sta rPtr+3
    sta rPtr+5
    sta rPtr+7
    sta rPtr+9
    sta rPtr+11
    bne .words
.figures                    ; rows 1 to 6. Noughts in front are not shown
    lda TextHi,y
    sta rPtr+1
    sta rPtr+3
    sta rPtr+5
    lda #>Figures
    sta rPtr+7
    sta rPtr+9
    sta rPtr+11
    txa
    bne .three
    lda #>Figures           ; how far has four, and they are ready
    sta rPtr+5
    lda rFar
    sta rPtr+4
    lda rFar+1
    sta rPtr+6
    lda rFar+2
    sta rPtr+8
    lda rFar+3
    sta rPtr+10
    jmp .words
.three
    lda #10
    sta rBlank
    lda LowAt,x
    sta rLast
    ldy HighAt,x
    lda $00,y
    and #15
    FIGURE rPtr+6
    ldy rLast
    lda $00,y
    lsr
    lsr
    lsr
    lsr
    FIGURE rPtr+8
    lda $00,y
    and #15
    tax
    lda FigureLo,x
    sta rPtr+10
.words
    ldy #6
    sty rLine
.gap
    lda INTIM
    bne .gap
    lda (rPtr),y
    sta GRP0
    jmp .draw

    ALIGN 64
.draw
    DRAW_LINE 1
    lda (rPtr),y
    sta GRP0                ; 66
    DRAW_LINE 2
    bmi .drawn
    lda (rPtr),y
    sta GRP0
    jmp .draw
.drawn
    lda #0                  ; it is off the picture by now
    sta GRP0
    sta GRP1
    sta GRP0
    inc rRow
    ldx rRow
    cpx #ROWS_SHOWN
    beq .last
    jmp .row
.last
    lda #0
    sta VDELP0
    sta VDELP1
    ldx #PAGE_END
.below
    sta WSYNC
    dex
    bne .below
ReportDone
    sta WSYNC
    lda #2
    sta VBLANK
    lda #0
    sta COLUBK
    jmp ToGame
.tens                       ; A, under 20, in tens
    cmp #10
    bcc .few
    adc #5                  ; the carry is set: 6
.few
    rts
HighAt  .byte 0,rCoins,rZero,rZero,rZero,rZero
LowAt   .byte 0,rSave+10,rStars,rSave+16,rRamps,rBolts

; ------------------------------------------------------------------- the code
; It is made while the screen is black, in three frames or so. The squares are in the
; extra memory, where the ground's colours were, as four strips of 29. The figures of
; the run are in rSave. The code of an empty message is copied first; then each byte of
; the message goes in, and each 1 in it turns one square over.
Code SUBROUTINE
    lda qStage
    bmi ShowCode
    sta WSYNC
    lda #242
    sta TIM64T
.more
    lda INTIM
    cmp #45                 ; longer than any piece takes
    bcc .enough
    lda qStage
    bmi .enough
    jsr Piece
    jmp .more
.enough
    lda INTIM
    bne .enough
    ldx #CODE_REST
.rest
    sta WSYNC
    dex
    bne .rest
    jmp ReportDone
CODE_REST = 1

ShowCode SUBROUTINE
    ldx #QUIET
    lda #$0E
    sta WSYNC
    sta COLUBK
    lda #0
    sta COLUPF
.above
    sta WSYNC
    dex
    bne .above
    ldy #QR_N-1
.square
    ldx #SQUARE
SquareLine
    sta WSYNC
    lda #0
    sta PF0                 ; 5: nothing at the left
    lda SCR,y
    sta PF1                 ; 12
    lda SCR+29,y
    sta PF2                 ; 19
    lda SCR+99,y
    nop
    nop
    nop
    sta PF0                 ; 32: after the left side's has gone by
    lda SCR+58,y
    bit frame
    sta PF1                 ; 42
    lda SCR+99,y
    and #1
    sta PF2                 ; 51
    dex
    bne SquareLine          ; 56
    SAMEPAGE SquareLine
    dey
    bpl .square
    sta WSYNC
    lda #0
    sta PF0
    sta PF1
    sta PF2
    ldx #QUIET-1
.below
    sta WSYNC
    dex
    bne .below
    jmp ReportDone

; One piece of the work: stage 0 gets things ready, 1 to 18 are two letters each, 19 is
; the last letter, and then the correction bytes, one at a time.
Piece SUBROUTINE
    ldx qStage
    inc qStage
    dex
    bpl .letters
    ldx #86
.copy
    lda QrBase,x
    sta SCW,x
    dex
    bpl .copy
    ldx #28
.copy2
    lda QrBase+87,x
    sta SCW+99,x
    dex
    bpl .copy2
    ldx #QR_EC-1
.start
    lda QrStart,x
    sta qEc,x
    dex
    bpl .start
    lda chosen
    ora #EDITION*16
    sta qHead
    lda distHi
    sta qHead+1
    lda distLo
    sta qHead+2
    lda #0
    sta qAt
    sta qBits
    sta qCheck
    lda #QR_HEAD            ; what is in the byte so far, after a 1
    sta qByte
    lda #<QrPath
    sta qPtr
    lda #>QrPath
    sta qPtr+1
    rts
.letters
    cpx #18
    beq .last
    bcs .correct
    lda #QR_GAME            ; the first of them says which game it is
    cpx #0
    beq .game
    jsr Letter
.game
    sta qFirst
    jsr Letter
    ldx qFirst              ; 45 times the first, and the second: 11 bits
    clc
    adc QrTimesLo,x
    sta qLow
    lda QrTimesHi,x
    adc #0
    ldx #5
.up
    asl qLow
    rol
    dex
    bne .up
    sta qHigh
    ldy #11
    bne Emit
.last
    lda qCheck              ; alone: 6 bits. Then three noughts to end with
    asl
    asl
    sta qHigh
    lda #0
    sta qLow
    ldy #9
    bne Emit
.correct
    cpx #18+QR_EC           ; the last of them?
    bne .on
    lda #$80
    sta qStage
.on
    lda qEc-19,x
    jmp Turn

; The next five bits of the report, as a letter.
Letter SUBROUTINE
    lda #0
    sta qLetter
    ldx #5
.bit
    lda qBits
    bne .have
    ldy qAt
    inc qAt
    lda.wy rSave,y
    sta qValue
    lda #8
    sec
    sbc QrBits,y
    sta qLast
    lda QrBits,y
    sta qBits
    ldy qLast
    beq .have
.left
    asl qValue
    dey
    bne .left
.have
    asl qValue
    rol qLetter
    dec qBits
    dex
    bne .bit
    lda qCheck
    asl
    asl
    adc qCheck              ; the carry is clear: under 32 each time
    clc
    adc qLetter
    and #31
    sta qCheck
    lda qLetter
    rts

; Y bits, from the top of qHigh and qLow.
Emit SUBROUTINE
.bit
    asl qLow
    rol qHigh
    rol qByte               ; the 1 that was put in first comes out after eight
    bcc .on
    sty qCount
    lda qByte
    jsr Byte
    lda #1
    sta qByte
    ldy qCount
.on
    dey
    bne .bit
    rts

; A byte of the message: into the correction bytes, and then its squares. The
; correction bytes go down one, and what fell off is added times the generator.
Byte SUBROUTINE
    pha
    eor qEc
    beq .nothing
    tax
    lda QrLog,x
    sta qLast
    ldx #0
.r
    lda QrGen,x
    clc
    adc qLast
    adc #0                  ; less 255, if it is over
    tay
    lda QrExp,y
    cpx #QR_EC-1
    beq .top
    eor qEc+1,x
    sta qEc,x
    inx
    bne .r
.nothing
    ldx #0
.z
    lda qEc+1,x
    sta qEc,x
    inx
    cpx #QR_EC-1
    bne .z
    lda #0
.top
    sta qEc+QR_EC-1
    pla
; The squares of the byte in A.
Turn
    sta qLast
    ldy #0
.t
    asl qLast
    bcc .no
    lda (qPtr),y
    tax
    iny
    lda (qPtr),y
    eor SCR,x
    sta SCW,x
    dey
.no
    iny
    iny
    cpy #16
    bne .t
    tya
    clc
    adc qPtr
    sta qPtr
    bcc .same
    inc qPtr+1
.same
    rts
