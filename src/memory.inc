; The console's memory, and the 128 bytes more on the cartridge.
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
L_PAGE  = 12
L_DELAY = 16
L_FINE  = 20                ; the nudge, and 2 if missile 0's rail shows behind it
L_TOP   = 24
L_PAGE2 = 28
DRAWW   = SCW + 97          ; 2: where the code that draws the track is
DRAWR   = SCR + 97
STAGEW  = SCW + 99          ; places since the last lap began
STAGER  = SCR + 99
LAPW    = SCW + 100         ; laps done
LAPR    = SCR + 100
SEENW   = SCW + 101         ; the level when that was last counted
SEENR   = SCR + 101

; What is counted during a run, for the report: see tools/report.py
STATS   = 26
STATW   = SCW + 102
STATR   = SCR + 102
ST_COINS = 10               ; ten places first, a byte each
ST_SEEN  = 11
ST_HIGH  = 12               ; the hundreds of both
ST_BOLTS = 13
ST_RAMPS = 14
ST_DECOY = 15
ST_JUMPS = 16
ST_CRASH = 17               ; how many, and 16 times what the last one was
ST_LOG   = 18               ; the first four: which hundred, and what and which ten

; What can be on the track
COIN    = 1
FENCE   = 2                 ; can be jumped
TRAIN   = 3                 ; or an elephant, a speedboat, a flying saucer: comes at you
SLOW    = 4                 ; stays where it is: a person, a zebra, an octopus, an alien
RAMP    = 5
AIRCOIN = 6
BOLT    = 7                 ; faster, and coins count double

BOLTTIME = 150              ; five seconds
STARPRICE = $50             ; coins for a star
CLEAR   = 12                ; high enough to go over anything
JUMPTIME = 26
TOPSPEED = $0300            ; it never gets faster than this, but for the bolt
BOLTSPEED = $0380           ; and with it, not faster than this
HOLD    = 120               ; frames to hold the button to get back to the title

; What the strip at the bottom can say: 0 to 3 stars, and then
S_OVER   = 4
S_NAME   = 5
S_DOUBLE = S_NAME+PLACES
S_LAP    = S_DOUBLE+1       ; LAP 2 to LAP 7
S_PLAY   = S_LAP+6          ; and the menu: PLAY, the places,
S_PLACE  = S_PLAY+1
S_DAY    = S_PLACE+PLACES   ; DAY, NIGHT,
S_SOUND  = S_DAY+2          ; SOUND, NO SOUND,
S_COLOUR = S_SOUND+2        ; COLOUR, CONTRAST,
S_HOW    = S_COLOUR+2       ; HOW TO PLAY
S_REPORT = S_HOW+1          ; and after a run, REPORT
MENU     = 6                ; lines in it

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
railOn   ds 1               ; is missile 0's rail showing behind it?
event    ds 1               ; the next thing down the screen
delay    ds 1
fine     ds 1
skyPtr   ds 2
digit    ds 12
skyline  ds 18
tmp      ds 1
tmp2     ds 1
; The game
frame    ds 1
state    ds 1               ; 0 the title, 1 running, 2 crashed, 3 HOW TO PLAY, 4 the report
held     ds 1               ; stick and button last frame
runX     ds 1
lane     ds 1               ; 0 left, 1 middle, 2 right
jump     ds 1               ; counts down while in the air
fly      ds 1               ; how much of the flight from a ramp is left
height   ds 1               ; rows off the ground
stride   ds 1
mirror   ds 1               ; 8 when the runner is drawn the other way round
speed    ds 1
speedLo  ds 1
bolt     ds 1               ; how much longer it lasts, in pairs of frames
rate     ds 1               ; the speed, with the bolt's added
rateLo   ds 1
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
sign     ds 1               ; which way the track bends
runMask  ds 1               ; how a run of coins changes track: see NextLane
runKind  ds 1               ; coins on the track, or in the air
kind     ds 4               ; 0 none, or as named in game.inc
where    ds 4               ; which track
far      ds 4               ; how far away
rnd      ds 1
rnd2     ds 1
coins    ds 1
stars    ds 1               ; second chances, 0 to 3
again    ds 1               ; down, but a star was spent, so the run goes on;
                            ; or, in states 3 and 4, the QR code is up
strip    ds 1               ; what the strip at the bottom shows
distLo   ds 1
distHi   ds 1
distSub  ds 1
night    ds 1               ; 0 or 1
place    ds 1               ; 0 city, 1 safari, 2 water, 3 mountain, 4 space
chosen   ds 1               ; the look a run starts with
look     ds 1               ; the colours of the ground: place x 2 + night
lookOld  ds 1               ; and what they were
townNew  ds 1               ; the skyline has to change
nightAt  ds 1               ; rows above this have changed over
snd      ds 1               ; which sound
sndTime  ds 1
wait     ds 1               ; after a crash; or how long the button is held; or
                            ; the line of the menu
level    ds 1               ; places gone through in this run
options  ds 1               ; bit 7 more contrast, bit 6 no sound, bit 3 the switch
rails    ds 1               ; which track missile 1 draws: 1 left, 2 middle, 3 right
bank     ds 1               ; that draws the track this time
warn     ds 1               ; the colour of that rail
    ECHO "Memory used:", [* - $80]d, "of 128"

; The report borrows what the picture and the track use.
    SEG.U REPORT
    ORG runPtr+4            ; the ground borrows the first four
rSave    ds STATS           ; what was counted
rPtr     ds 12              ; the page's six pictures
rFar     ds 4               ; and the four figures of how far
    ORG rSave+STATS
qHead    ds 3               ; the code: where it started, and how far. They follow what was counted
qEc      ds 15              ; the correction bytes
qPtr     ds 2
    IF * != tmp
    ERR
    ENDIF
qLast    ds 1               ; tmp and tmp2: the rules use them, so these last no longer than a frame
qCount   ds 1
    ORG kind
rRow     ds 1
rLine    ds 1
rLast    ds 1
rBlank   ds 1
rZero    ds 1
rCoins   ds 1
rStars   ds 1
rRamps   ds 1
rBolts   ds 1
rName    ds 2
    ORG kind
qStage   ds 1
qFirst   ds 1
qLow     ds 1
qHigh    ds 1
qCheck   ds 1
qLetter  ds 1
qBits    ds 1
qValue   ds 1
qAt      ds 1
qByte    ds 1
    IF * > rnd
    ERR
    ENDIF
