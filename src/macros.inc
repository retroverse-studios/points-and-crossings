; Shared by the banks that draw.

    MAC SAMEPAGE                ; a loop that must not cross a page
    IF >{1} != >*
        ECHO "Loop crosses a page:", {1}
        ERR
    ENDIF
    ENDM

; The second line, when player 1 is being moved. The place is a wait in steps
; of 15 dots, and then a nudge. A wait of 0 is for the far left.
    MAC MOVE_P1
    sta WSYNC
    sta HMOVE               ; 3
    lda #0
    sta GRP1
    stx GRP0                ; 11
    lda (colA),y
    sta COLUP0              ; 19
    ldx delay               ; 22
    bne .far
    sta HMCLR               ; 27
    sta RESP1               ; 30
    lda fine
    sta HMP1
    dey
    jmp .done
.far
    sta HMCLR               ; 28
.wait
    dex
    bne .wait
    IF >.wait != >*
    ERR
    ENDIF
    sta RESP1               ; 30 + 5 x delay, so 15 dots a step
    lda fine
    sta HMP1
    dey                     ; 73 at the furthest
.done
    ENDM

