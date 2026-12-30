; The title page: the name in blocks, three rails that cross, and the menu. It
; makes its own frames until PLAY is chosen.

MENU    = 3                 ; lines in it

TitlePage SUBROUTINE
    lda #2
    sta WSYNC
    sta VSYNC
    sta WSYNC
    sta WSYNC
    lda #0
    sta WSYNC
    sta VSYNC
    lda #44
    sta TIM64T
    inc frame
    lda #0
    sta AUDV0
    sta AUDV1
    sta REFP0
    sta REFP1
    sta VDELP0
    sta VDELP1
    jsr Random
    jsr Switches
    jsr Choose
    ; The ground goes by, and the runner runs.
    lda frame
    and #31
    sta tmp
    ldx #<ViewRun0
    lda frame
    and #8
    beq .pose
    ldx #<ViewRun1
.pose
    stx runPtr
    lda #>ViewRun0
    sta runPtr+1
    ldx #4
.each
    lda TitleAt,x
    jsr PutAt
    dex
    bpl .each
    sta WSYNC
    sta HMOVE
    ldx #6
.settle
    dex
    bne .settle
    sta HMCLR
    lda #$15                ; a double runner, and rails two dots wide
    sta NUSIZ0
    lda #TRAINSIZE
    sta NUSIZ1
    lda #$10
    sta CTRLPF
.vwait
    lda INTIM
    bne .vwait
    sta WSYNC
    sta VBLANK
    sta COLUBK
    ldx #TOPGAP
.top
    sta WSYNC
    dex
    bne .top

    ; The name, and the town under it.
    ldy #NAMELINES-1
Name
    sta WSYNC
    lda NameInk,y
    sta COLUPF
    ldx NameRow,y           ; 11
    lda Name0,x
    sta PF0                 ; 18
    lda Name1,x
    sta PF1
    lda Name2,x
    sta PF2                 ; 32
    lda Name3,x
    sta PF0                 ; 39
    lda Name4,x
    sta PF1
    lda Name5,x
    sta PF2                 ; 53
    dey
    bpl Name
    SAMEPAGE Name
    sta WSYNC
    lda #0
    sta PF0
    sta PF1
    sta PF2
    lda #RAIL
    sta COLUPF
    sta COLUP0
    sta COLUP1
    lda #2
    sta ENAM0
    sta ENAM1
    sta ENABL
    ldy #VIEWLINES-1
    clc
View
    sta WSYNC
    sta HMOVE
    lda ViewFar,y
    adc tmp                 ; never more than 62, so it never carries
    and #$10
    ora #$C2
    sta COLUBK              ; 17
    lda (runPtr),y
    sta GRP0                ; 25
    lda ViewClothes,y
    sta COLUP0
    lda ViewTrain,y
    sta GRP1                ; 39
    lda ViewPaint,y
    sta COLUP1
    lda ViewLeft-1,y
    sta HMM0
    lda ViewRight-1,y
    sta HMM1                ; 60
    dey
    bne View
    SAMEPAGE View
    sta WSYNC
    sty COLUBK
    sty ENAM0
    sty ENAM1
    sty ENABL
    sty GRP0
    sty GRP1
    sta WSYNC

    ; The menu.
    lda #0
    sta picPtr
.item
    sta WSYNC
    sta WSYNC
    ldx picPtr
    lda #S_MENU
    cpx #1
    bcc .which
    beq .sound
    lda #S_MENU+3
    bit options
    bpl .which
    bmi .other
.sound
    lda #S_MENU+1
    bit options
    bvc .which
.other
    clc
    adc #1
.which
    tay
    lda #$08
    cpx wait
    bne .grey
    lda #$1E
.grey
    pha
    tya
    tax
    pla
    jsr Words
    inc picPtr
    lda picPtr
    cmp #MENU
    bne .item
    ldx #ENDGAP
.end
    sta WSYNC
    dex
    bne .end
    lda #2
    sta VBLANK
    lda state
    cmp #3
    beq .stay
    jmp ToGame
.stay
    sta WSYNC
    lda #37
    sta TIM64T
TitleWait
    lda INTIM
    bne TitleWait
    jmp TitlePage
TOPGAP = 4
ENDGAP = 2

; Up and down to move, the button to choose. Left and right change a setting too.
Choose SUBROUTINE
    lda SWCHB
    lsr
    bcc .play               ; RESET: the game sees it next, and starts a run
    lsr
    lda #$0F                ; SELECT goes in bit 1, for the next line
    bcs .noSelect
    lda #$0D
.noSelect
    sta tmp
    lda SWCHA
    ora #$0F
    and #$F0
    ora tmp
    bit INPT4
    bmi .noButton
    and #$FE
.noButton
    tax
    eor #$FF
    and held
    stx held
    sta tmp
    ldx wait
    and #$22                ; down, or SELECT
    beq .notDown
    inx
    cpx #MENU
    bcc .moved
    ldx #0
.notDown
    lda tmp
    and #$10
    beq .moved
    dex
    bpl .moved
    ldx #MENU-1
.moved
    stx wait
    lda tmp
    and #$C1                ; right, left or the button
    beq .none
    txa
    bne .setting
    lda tmp
    lsr
    bcc .none
.play
    lda #0
    sta wait
    sta frame               ; the place's name first
    jmp StartScreen
.setting
    lda options
    eor Setting-1,x
    sta options
.none
    rts
Setting .byte $40,$80

; Runner, train, left rail, right rail, middle rail
TitleAt .byte CENTRE+RUNX,CENTRE+TRAINX,CENTRE-VIEWTOP+4,CENTRE+VIEWTOP+4,CENTRE+4

    ALIGN 64
PutAt SUBROUTINE                       ; object X at A
    sec
    sta WSYNC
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
    sta HMP0,x
    sta RESP0,x
    rts
