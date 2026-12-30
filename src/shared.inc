; Needed in more than one bank.

; Go to the place and time of day in A. The new colours come down the track.
Show SUBROUTINE
    ldx look
    stx lookOld
    sta look
    lsr
    sta place
    lda #0
    rol
    sta night
    lda #65
    sta nightAt
    sta townNew
    rts

LaneX    .byte CENTRE-43,CENTRE-8,CENTRE+27
