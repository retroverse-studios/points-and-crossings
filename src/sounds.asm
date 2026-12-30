; Bank 14: the sounds. There is plenty of room left here.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    SEG CODE
    ORG $F000
    ds 256,0
PlaySounds
    jsr Sounds
    jmp FromSounds

; -------------------------------------------------------------- the sounds
Sounds SUBROUTINE
    lda sndTime
    beq .quiet
    dec sndTime
    ldx snd
    cpx #1
    beq .coin
    cpx #2
    beq .hop
    cpx #4
    beq .launch
    cpx #5
    beq .zap
    ; A crash: a noise that falls and fades.
    lsr
    lsr
    sta AUDV0
    eor #$0F
    sta AUDF0
    lda #8
    sta AUDC0
    bne .second
.coin
    ldx #9
    cmp #5
    bcs .low
    ldx #6
.low
    stx AUDF0
    lda #4
    sta AUDC0
    lda #6
    sta AUDV0
    bne .second
.hop
    clc
    adc #6
    sta AUDF0
    lda #12
    sta AUDC0
    lda #4
    sta AUDV0
    bne .second
.zap                        ; a crackle over a rising note
    and #3
    asl
    asl
    sta tmp
    lda sndTime
    lsr
    clc
    adc tmp
    sta AUDF0
    lda #4
    sta AUDC0
    lda #8
    sta AUDV0
    bne .second
.launch                     ; up and up
    sta AUDF0
    lda #12
    sta AUDC0
    lda #6
    sta AUDV0
    bne .second
.quiet
    sta AUDV0
.second
    ; Feet, or a train if one is close.
    lda state
    cmp #1
    bne .hush
    ldx #0
.look
    lda kind,x
    cmp #TRAIN
    beq .train
    inx
    cpx #4
    bne .look
    ldy height
    bne .hush
    lda #8
    sta AUDC1
    lda place
    cmp #2
    beq .skis
    lda stride
    and #$0F
    cmp #4
    bcs .hush
    lda #20
    sta AUDF1
    lda #2
    sta AUDV1
    rts
.skis                       ; water going by
    lda #3
    sta AUDF1
    lda #1
    sta AUDV1
    rts
.train
    lda far,x
    lsr
    lsr
    lsr
    lsr
    eor #$0F
    sta AUDV1
    ldx place
    lda EngineC,x
    sta AUDC1
    lda frame
    and EngineBeat,x
    beq .up
    lda #1
.up
    clc
    adc EngineF,x
    sta AUDF1
    rts
; A train, heavy feet, an outboard motor, a hum.
EngineC    .byte 3, 8, 7, 4
EngineF    .byte 12, 28, 18, 20
EngineBeat .byte 4, 8, 2, 2
.hush
    lda #0
    sta AUDV1
    rts

    ECHO "Sound bank free:", [STUBS - *]d
    include "switches.inc"
