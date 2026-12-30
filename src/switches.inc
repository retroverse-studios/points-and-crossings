; The same bytes in every bank, so the program can step from one to another.
; Each jump is only ever taken to a bank where its label exists. Touching $FFE0
; to $FFEF changes bank, so nothing may be kept there.
;
;   bank 0          the game
;   bank 1          the sky, and the colours of the ground
;   banks 2 to 4    the track in the first place, drawn three ways
;   banks 5 to 13   the same for the other three
;   bank 14         the sounds
;   bank 15         spare
STUBS = $FFA6
    IFNCONST Top
Top = 0
Strip = 0
PaintGround = 0
    ENDIF
    IFNCONST AfterPicture
AfterPicture = 0
AfterGround = 0
AfterSounds = 0
Reset = 0
    ENDIF
    IFNCONST PlaySounds
PlaySounds = 0
    ENDIF
    IF * > STUBS
    ECHO "This bank is too full by", [* - STUBS]d
    ERR
    ENDIF
    ORG STUBS
ToTop
    sta $FFE1
    jmp Top
ToTrack                     ; X = the bank
    sta $FFE0,x
    jmp ROW_AT
ToStrip
    sta $FFE1
    jmp Strip
ToGame
    lda $FFE0               ; this form is how some emulators know the cartridge
    jmp AfterPicture
ToSounds
    sta $FFEE
    jmp PlaySounds
FromSounds
    lda $FFE0
    jmp AfterSounds
ToGround
    sta $FFE1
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
