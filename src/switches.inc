; The same bytes in every bank, so the program can step from one to another.
; Each jump is only ever taken in the bank where its label exists.
;
;   bank 0         the game
;   banks 1 to 3   the picture in the first era, drawn three ways
;   banks 4 to 6   the picture in the second
;   bank 7         the colours of the ground
    IFNCONST Picture
Picture = 0
    ENDIF
    IFNCONST PaintGround
PaintGround = 0
    ENDIF
    IFNCONST AfterPicture
AfterPicture = 0
AfterGround = 0
Reset = 0
    ENDIF
    IF * > $FFD4
    ECHO "This bank is too full by", [* - $FFD4]d
    ERR
    ENDIF
    ORG $FFD4
ToPicture                   ; X = the bank
    sta $FFF4,x
    jmp Picture
ToGame
    sta $FFF4
    jmp AfterPicture
ToGround
    sta $FFFB
    jmp PaintGround
FromGround
    sta $FFF4
    jmp AfterGround
Start
    sta $FFF4
    jmp Reset
    ORG $FFFA
    .word Start, Start, Start
