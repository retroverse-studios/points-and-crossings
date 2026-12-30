; For the rules and the title page.

Random SUBROUTINE
    lda rnd
    asl
    rol rnd2
    bcc .r
    eor #$2D
.r
    sta rnd
    rts

; The colour switch gives more contrast at B/W. What counts is moving it, so the
; menu can change the same thing.
Switches SUBROUTINE
    lda SWCHB
    eor options
    and #8
    beq .same
    eor options
    and #$7F
    sta options
    and #8
    bne .same
    lda options
    ora #$80
    sta options
.same
    rts

; The start screen, in the place last chosen, with the track clear.
StartScreen SUBROUTINE
    lda #0
    sta state
    sta pending
    sta runLeft
    sta jump
    sta fly
    sta height
    sta kind
    sta kind+1
    sta kind+2
    sta kind+3
    lda #30
    sta gap
    lda #$40
    sta speedLo
    lda #1
    sta speed
    sta lane
    lda chosen
    jmp Show
