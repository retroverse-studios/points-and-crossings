; Points & Crossings: the test cartridge.
; 8K, two banks, with a Superchip (128 bytes more memory). NTSC.
; Bank 0 runs the game. Bank 1 draws the picture.

    processor 6502
    include "vcs.h"
    include "numbers.inc"

SCW     = $F000             ; the extra memory: write here
SCR     = $F080             ; and read it back here

; In the extra memory
BANDW   = SCW               ; 65: the colour of each row of ground
BANDR   = SCR
LISTW   = SCW + 65          ; what is on the track, nearest first
LISTR   = SCR + 65
L_PTR   = 0                 ; four of each
L_SIZE  = 4
L_END   = 8
L_LEFT  = 12
L_DELAY = 16
L_FINE  = 20
L_TOP   = 24

    SEG.U VARS
    ORG $80
; Used while drawing
runPtr   ds 2               ; the runner's picture
colA     ds 2               ; colours for the left rail
colB     ds 2               ; colours for the runner
turnPtr  ds 2               ; the sideways nudges for this bend
picPtr   ds 2
picCol   ds 2
top      ds 1               ; draw from the row below this one
end      ds 1               ; and stop at this one
leftOn   ds 1               ; is the left rail showing behind it?
event    ds 1               ; the next thing down the screen
delay    ds 1
fine     ds 1
skyPtr   ds 2
digit    ds 12
tmp      ds 1
tmp2     ds 1
skyline  ds 18
; The game
frame    ds 1
state    ds 1               ; 0 waiting, 1 running, 2 crashed
held     ds 1               ; stick and button last frame
runX     ds 1
lane     ds 1               ; 0 left, 1 middle, 2 right
jump     ds 1               ; counts down while in the air
stride   ds 1
mirror   ds 1               ; 8 when the runner is drawn the other way round
speed    ds 1
speedLo  ds 1
stepLo   ds 1
step     ds 1               ; how far this frame
cam      ds 1               ; how far in all, in half steps for the bands
bendNow  ds 1               ; 0 to 20, 10 is straight
bendTo   ds 1
bendTime ds 1
turned   ds 1
gap      ds 1               ; until the next thing appears
pending  ds 1               ; a train is on its way
runLeft  ds 1               ; coins still to come in this run
runLane  ds 1
kind     ds 4               ; 0 none, 1 coin, 2 barrier, 3 train
where    ds 4               ; which track
far      ds 4               ; how far away
count    ds 1
rnd      ds 1
rnd2     ds 1
coins    ds 1
distLo   ds 1
distHi   ds 1
distSub  ds 1
night    ds 1               ; 0 or 1
nightAt  ds 1               ; rows above this have changed over
snd      ds 1               ; which sound
sndTime  ds 1
wait     ds 1
    ECHO "Memory used:", [* - $80]d, "of 128"

    SEG CODE
; ------------------------------------------------------------- the switches
; The same bytes in both banks, so the program can step from one to the other.
    MAC SWITCHES
    ORG {1} + $FE0
    RORG $FFE0
{2}ToPicture
    sta $FFF9
    jmp Picture
{2}ToGame
    sta $FFF8
    jmp AfterPicture
{2}Start
    sta $FFF8
    jmp Reset
    ORG {1} + $FFA
    RORG $FFFA
    .word {2}Start, {2}Start, {2}Start
    ENDM

    ORG $1000
    RORG $F000
    ds 256,0
    include "game.inc"
    include "bank0.inc"
    ECHO "Bank 0 free:", [$FFE0 - *]d
    SWITCHES $1000, Game_

    ORG $2000
    RORG $F000
    ds 256,0
    include "digits.inc"
    include "picture.inc"
    include "bank1.inc"
    include "bank1pics.inc"
    ECHO "Bank 1 free:", [$FFE0 - *]d
    SWITCHES $2000, Pic_
