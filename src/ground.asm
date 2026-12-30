; Bank 12: the colours of the ground.
;
; The ground is coloured while nothing is being drawn.
; Each row knows how far away it is. Add how far we have run, and one bit of
; the answer says which of the two colours it is. New colours, for night or for
; another place, come down the track from the horizon.

    processor 6502
    include "vcs.h"
    include "numbers.inc"
    include "memory.inc"

    MAC BAND                ; the row X + {2}, in the colours of {1}
    lda Ground+{2},x
    adc tmp
    and #32
    bne .two
    lda BandA{1}+{2},x
    bcc .put
.two
    lda BandB{1}+{2},x
.put
    sta BANDW+{2},x
    ENDM
    MAC BANDS               ; five rows
    clc
    BAND {1},0
    BAND {1},1
    BAND {1},2
    BAND {1},3
    BAND {1},4
    jmp Step
    ENDM

    MAC KEEP                ; the next {1} bytes all in one page
    IF >. != >(. + {1} - 1)
    ALIGN 256
    ENDIF
    ENDM
PAINTER = 104               ; how long each of the parts below is

    SEG CODE
    ORG $F000
    ds 256,0
newLook = picPtr            ; borrowed: the picture sets them again
oldLook = picCol

PaintGround SUBROUTINE
    bit options
    bpl .colours
    ldy #PLACES*2           ; more contrast: the same everywhere
    lda PaintLo,y
    sta newLook
    sta oldLook
    lda PaintHi,y
    sta newLook+1
    sta oldLook+1
    bne .chosen
.colours
    ldy look
    lda PaintLo,y
    sta newLook
    lda PaintHi,y
    sta newLook+1
    ldy lookOld
    lda PaintLo,y
    sta oldLook
    lda PaintHi,y
    sta oldLook+1
.chosen
    lda cam
    asl
    ldy stepLo
    bpl .whole
    ora #1
.whole
    and #63
    sta tmp                 ; under 64, so the sums never carry
    ; The far rows hardly change, so they take turns: half on each frame.
    ldx #60
    lda frame
    lsr
    bcc Five
    ldx #55
Five
    cpx nightAt
    bcc .old
    jmp (newLook)           ; this row has changed over
.old
    jmp (oldLook)
Step
    cpx #30
    bcs .far
    txa
    sbc #4                  ; the carry is clear: 5
    tax
    bcs Five
    jmp FromGround
.far
    txa
    sbc #10
    cmp #30
    bcs .set
    lda #25
.set
    tax
    jmp Five

    KEEP PAINTER
Paint0 SUBROUTINE
    BANDS 0
    KEEP PAINTER
Paint1 SUBROUTINE
    BANDS 1
    KEEP PAINTER
Paint2 SUBROUTINE
    BANDS 2
    KEEP PAINTER
Paint3 SUBROUTINE
    BANDS 3
    KEEP PAINTER
Paint4 SUBROUTINE
    BANDS 4
    KEEP PAINTER
Paint5 SUBROUTINE
    BANDS 5
    KEEP PAINTER
Paint6 SUBROUTINE
    BANDS 6
    KEEP PAINTER
Paint7 SUBROUTINE
    BANDS 7
    KEEP PAINTER
Paint8 SUBROUTINE
    BANDS 8
    KEEP PAINTER
Paint9 SUBROUTINE
    BANDS 9
    KEEP PAINTER
Paint10 SUBROUTINE
    BANDS 10
    IF . - Paint10 != PAINTER
    ECHO "PAINTER is wrong"
    ERR
    ENDIF
PaintLo .byte <Paint0, <Paint1, <Paint2, <Paint3, <Paint4, <Paint5, <Paint6, <Paint7, <Paint8, <Paint9, <Paint10
PaintHi .byte >Paint0, >Paint1, >Paint2, >Paint3, >Paint4, >Paint5, >Paint6, >Paint7, >Paint8, >Paint9, >Paint10

    include "ground.inc"
    ECHO "Ground bank free:", [STUBS - *]d
    include "switches.inc"
