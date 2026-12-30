; The same bytes in every bank, so the program can step from one to another.
; Each jump is only ever taken in the bank where its label exists.
    IFNCONST Picture
Picture = 0
    ENDIF
    IFNCONST AfterPicture
AfterPicture = 0
Reset = 0
    ENDIF
    ORG $FFE0
ToPicture                   ; X = 1, 2 or 3
    sta $FFF6,x
    jmp Picture
ToGame
    sta $FFF6
    jmp AfterPicture
Start
    sta $FFF6
    jmp Reset
    ORG $FFFA
    .word Start, Start, Start
