; The same bytes in every bank, so the program can step from one to another.
; Each jump is only ever taken to a bank where its label exists. Touching $FFE0
; to $FFEF changes bank, so nothing may be kept there.
;
;   bank 0          the game
;   bank 1          the sky
;   banks 2 and 3   the track in the first place
;   banks 4 to 11   the same for the other four
;   bank 12         the colours of the ground
;   bank 13         the report of a run
;   bank 14         the rules, and the sounds
;   bank 15         words
STUBS = $FFA6
    IFNCONST Top
Top = 0
    ENDIF
    IFNCONST PaintGround
PaintGround = 0
    ENDIF
    IFNCONST Strip
Strip = 0
    ENDIF
    IFNCONST AfterPicture
AfterPicture = 0
AfterGround = 0
AfterRules = 0
Reset = 0
    ENDIF
    IFNCONST Rules
Rules = 0
    ENDIF
    IF * > STUBS
    ECHO "This bank is too full by", [* - STUBS]d
    ERR
    ENDIF
    ORG STUBS
ToTop
    sta $FFE1
    jmp Top
ToTrack                     ; X = the bank, and drawAt says where in it
    sta $FFE0,x
    jmp (DRAWR)
ToStrip
    sta $FFEF
    jmp Strip
ToGame
    lda $FFE0               ; this form is how some emulators know the cartridge
    jmp AfterPicture
ToRules
    sta $FFEE
    jmp Rules
FromRules
    lda $FFE0
    jmp AfterRules
ToGround
    sta $FFEC
    jmp PaintGround
FromGround
    lda $FFE0
    jmp AfterGround
Start
    sta $FFE0
    jmp Reset
    IF * > $FFE0
    ERR
    ENDIF
    ORG $FFF8
    .byte "EFSC"            ; and this is how the others do
    .word Start, Start
