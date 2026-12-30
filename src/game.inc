; The game: everything that happens while nothing is being drawn.

FIRSTX  = 20                ; the furthest left player 1 can be put
CROWD   = 3                 ; rows needed between two things, one above another

Reset SUBROUTINE
    sei
    cld
    ldx #0
    txa
.clear
    dex
    txs
    pha
    bne .clear
    ldx #$FF
    txs
    lda INTIM
    ora #1
    sta rnd
    lda #$5A
    sta rnd2
    jsr NewTown
    lda #10
    sta bendNow
    sta bendTo
    lda #72
    sta runX
    lda #3
    sta rails
    lda #1
    sta lane
    sta speed
    lda #$40
    sta speedLo
    lda #$FF
    sta held
    lda #8
    sta options
    lda #0
    sta CTRLPF
    sta SWACNT

; ---------------------------------------------------------------- one frame
Frame SUBROUTINE
    lda #2
    sta WSYNC
    sta VSYNC
    sta WSYNC
    sta WSYNC
    lda #0
    sta WSYNC
    sta VSYNC
    lda #44
    sta TIM64T
    inc frame
    jmp ToRules             ; the stick, what is met, what comes along, the sounds
AfterRules
    lda state
    cmp #3
    bcs HowToPlay
    lda place               ; two banks for each place, from bank 2. The second is
    asl                     ; for when missile 1 draws the right rail
    ldx rails
    cpx #3
    adc #2
    sta bank
    lda DrawLo-1,x
    sta DRAWW
    lda DrawHi-1,x
    sta DRAWW+1
    jsr PlaceThings
    jsr PlaceRails
    jsr Pointers
.vwait
    lda INTIM
    bne .vwait
    jmp ToTop

; Its page and its QR code are drawn by the bank for words, and the report's by its own. The code is taller than
; the game's picture, so it starts early and ends late.
HowToPlay
    lda #HOWX
    ldx #0
    jsr Place
    lda #HOWX+16
    ldx #1
    jsr Place
    sta WSYNC
    sta HMOVE
    lda #<ROW_AT1
    sta DRAWW
    lda #>ROW_AT1
    sta DRAWW+1
    ldx again
.hwait
    lda INTIM
    cmp HowEarly,x
    bne .hwait
    ldx #15
    lda state
    lsr
    bcs .words              ; 3
    ldx #13
.words
    jmp ToTrack
DrawLo  .byte <ROW_AT1,<ROW_AT2,<ROW_AT3
DrawHi  .byte >ROW_AT1,>ROW_AT2,>ROW_AT3
HowEarly .byte 0,10
HowLeft  .byte 37,27
HOWX    = 35                ; the first dot is three to the left of this

AfterPicture SUBROUTINE
    sta WSYNC               ; so the wait always ends at the same place in a line
    ldx state
    cpx #3
    bcc .game
    ldx again
    lda HowLeft,x
    sta TIM64T
    lda state
    lsr
    bcs .owait              ; 3, HOW TO PLAY
    txa
    bne .owait              ; the report's code is where the ground's colours go
    jsr NewTown             ; and its page used the skyline's place
    jmp ToGround
.game
    lda #37
    sta TIM64T
    jsr Travel
    jmp ToGround
AfterGround
.owait
    lda INTIM
    bne .owait
    jmp Frame

    include "shared.inc"

; ------------------------------------------------------------------ travel
Travel SUBROUTINE
    ; Slide towards the track wanted.
    ldx lane
    lda LaneX,x
    cmp runX
    beq .there
    bcs .right
    lda runX
    sbc #4                  ; the carry is clear: 5
    cmp LaneX,x
    bcs .setX
    lda LaneX,x
    bcc .setX
.right
    lda runX
    adc #4                  ; the carry is set: 5
    cmp LaneX,x
    bcc .setX
    lda LaneX,x
.setX
    sta runX
.there
    ; How high: a flight goes by how far, a jump by how long.
    lda fly
    beq .noFlight
    sec
    sbc step
    bcs .flying
    lda #0
.flying
    sta fly
    lsr
    lsr
    tax
    lda FlyHeight,x
    jmp .high
.noFlight
    ldx jump
    beq .ground
    dex
    stx jump
.ground
    lda Height,x
.high
    sta height
    lda state
    cmp #2
    bne .move
    lda #0
    sta step
    rts
.move
    ldx speed
    lda speedLo
    ldy bolt
    beq .usual
    clc
    adc #$C0                ; three quarters of a step more
    bcc .same
    inx
.same
    cpx #>BOLTSPEED
    bcc .allowed
    cmp #<BOLTSPEED
    bcc .allowed
    lda #<BOLTSPEED
.allowed
    sta tmp
    lda frame
    lsr
    bcc .keep
    dec bolt
.keep
    lda tmp
.usual
    sta rateLo
    stx rate
    clc
    adc stepLo
    sta stepLo
    lda rate
    adc #0
    sta step
    ; The ground moves in half steps, so it is smoother than whole ones.
    lda stepLo
    asl
    lda #0
    rol
    sta tmp
    lda cam                 ; whole steps
    clc
    adc step
    sta cam
    clc
    lda stride
    adc step
    sta stride

    ; The bends.
    lda frame
    and #3
    bne .noBend
    lda bendNow
    cmp bendTo
    beq .noBend
    bcs .less
    inc bendNow
    bne .noBend
.less
    dec bendNow
.noBend
    lda frame
    and #63
    bne .keepBend
    dec bendTime
    bpl .keepBend
    lda rnd
    and #1
    sta bendTime
    lda rnd2
    and #7
    tax
    lda BendPick,x
    sta bendTo
.keepBend
    ; The town slides the other way.
    lda turned
    clc
    adc bendNow
    sec
    sbc #10
    sta turned
    lda frame               ; only on frames when the ground has less to do
    lsr
    bcc .town
    lda townNew
    beq .sameTown
    jsr NewTown
    jmp .town
.sameTown
    lda turned
    bmi .goneLeft
    cmp #48
    bcc .town
    sbc #48
    sta turned
    jsr TownLeft
    jmp .town
.goneLeft
    cmp #$100-48
    bcs .town
    adc #48
    sta turned
    jsr TownRight
.town
    lda state
    bne .play
    jmp .moved              ; the start screen: things move, but nothing counts
.play
    ; How far, and faster with it.
    lda distSub
    clc
    adc step
    cmp #32
    bcc .sameDist
    sbc #32
    sta distSub
    sed
    lda distLo
    clc
    adc #1
    sta distLo
    lda distHi
    adc #0
    sta distHi
    cld
    lda speed
    cmp #>TOPSPEED
    bcc .faster
    lda speedLo
    cmp #<TOPSPEED
    bcs .fastest
.faster
    lda speedLo
    clc
    adc #2
    sta speedLo
    bcc .fastest
    inc speed
.fastest
    ; Day turns to night, or night to day, half way through a place. At every
    ; hundred it turns back, in the next place.
    lda look
    ldx distLo
    beq .nextPlace
    cpx #$50
    bne .moved
    eor #1
    jsr Show
    jmp .moved
.nextPlace
    eor #1
    clc
    adc #2
    cmp #PLACES*2
    bcc .go
    sbc #PLACES*2
.go
    jsr Show
    ; Each place starts a little slower than the last one ended, and a little
    ; faster than the last one started.
    ldx level
    inx
    beq .most
    stx level
.most
    cpx #LEVELS
    bcc .level
    ldx #LEVELS
.level
    lda StartHi-1,x
    sta speed
    lda StartLo-1,x
    sta speedLo
    jmp .moved
.sameDist
    sta distSub
.moved
    lda nightAt
    beq .settled
    dec nightAt
.settled
    ; Bring everything closer. Trains come faster than the ground does.
    ldx #3
.each
    lda kind,x
    beq .next
    lda far,x
    sec
    sbc step
    ldy kind,x
    cpy #TRAIN
    bne .notTrain
    sta tmp
    lda frame               ; half a step more: one on every second frame
    lsr
    lda tmp
    sbc #0
.notTrain
    cmp #240
    bcs .gone
    cmp #4
    bcs .stays
.gone
    lda #0
    sta kind,x
    beq .next
.stays
    sta far,x
.next
    dex
    bpl .each
    ; Close up: the nearest is always first.
    lda kind
    bne .first
    ldx #0
.shift
    lda kind+1,x
    sta kind,x
    lda where+1,x
    sta where,x
    lda far+1,x
    sta far,x
    inx
    cpx #3
    bne .shift
    lda #0
    sta kind+3
.first
    lda state
    beq Demo
    rts

; The title page plays itself. On every fourth frame: what is coming on each
; track? Get off the track of anything that has to be gone round, jump what can be
; jumped, and otherwise go after the coins, the ramps and the bolt.
; It borrows what is worked out afresh before every picture.
danger  = runPtr            ; how far off, for each track; 255 for nothing
what    = runPtr+3
wish    = runPtr+6          ; the track with something good on it
prize   = runPtr+7
prizeAt = picPtr
Demo SUBROUTINE
    lda frame
    and #3
    bne .done
    lda fly                 ; nothing matters from up there
    cmp #48
    bcs .done
    lda #$FF
    sta danger
    sta danger+1
    sta danger+2
    sta wish
    ldx #3                  ; the nearest last
.look
    lda far,x
    cmp #11
    bcc .next
    ldy where,x
    lda kind,x
    beq .next
    cmp #FENCE
    bcc .good
    cmp #SLOW+1
    bcs .good
    sta what,y
    lda far,x
    sta danger,y
    bcc .next
.good
    sta prize
    lda far,x
    cmp #24
    bcc .next
    sta prizeAt
    sty wish
.next
    dex
    bpl .look
    lda pending
    beq .decide
    ldy runLane
    lda #60
    cmp danger,y
    bcs .decide
    sta danger,y
    lda #TRAIN
    sta what,y
.decide
    ldx lane
    lda danger,x
    cmp #75
    bcs .free
    ldy what,x
    cpy #FENCE
    beq .near
    ; Go round it, to whichever side is clearer.
    cpx #1
    bne .middle
    ldy #0
    lda danger
    cmp danger+2
    bcs .go
    ldy #2
    bne .go
.middle
    ldy #1
    lda danger+1
    cmp danger,x
    bcc .done
.go
    sty lane
.done
    rts
.near
    cmp #39
    bcs .done
.jump
    lda jump
    ora fly
    bne .done
    lda #JUMPTIME
    sta jump
    rts
.free
    ldy wish
    bmi .done
    cpx wish
    beq .same
    bcc .right
    dex
    dex
.right
    inx
    lda danger,x
    cmp #90
    bcc .done
    stx lane
    rts
.same
    lda prize               ; one that floats
    cmp #AIRCOIN
    bne .done
    lda prizeAt
    jmp .near


LEVELS = 5
StartHi .byte 1,1,2,2,2
StartLo .byte $90,$E0,$30,$80,$A0
BendPick .byte 0,3,6,10,10,14,17,20
Height SUBROUTINE
    .byte 0,1,3,4,5,7,8,9,9,10,10,11,11,11,11,11,10,10,9,9,8,7,5,4,3,1,0

; The skyline of this place.
NewTown SUBROUTINE
    ldx place
    ldy TownEnd,x
    ldx #17
.copy
    lda Skylines,y
    sta skyline,x
    dey
    dex
    bpl .copy
    lda #0
    sta townNew
    rts
TownEnd
N SET 17
    REPEAT PLACES
    .byte N
N SET N+18
    REPEND

; Turning right moves the town left by a block, and the other way about.
TownLeft SUBROUTINE
    ldx #12
.row
    lda skyline,x
    and #$10
    cmp #$10
    ror skyline+5,x
    rol skyline+4,x
    ror skyline+3,x
    lda skyline+3,x
    and #8
    cmp #8
    ror skyline+2,x
    rol skyline+1,x
    ror skyline,x
    txa
    sec
    sbc #6
    tax
    bpl .row
    rts
TownRight SUBROUTINE
    ldx #12
.row2
    asl skyline+5,x         ; block 39 goes round to block 0
    php
    lsr skyline+5,x
    plp
    lda skyline,x
    and #$F0
    bcc .zero
    ora #8
.zero
    asl
    sta skyline,x           ; carry: block 3 goes to block 4
    ror skyline+1,x
    rol skyline+2,x         ; carry: block 19 goes to block 20
    lda skyline+3,x
    and #$F0
    bcc .zero2
    ora #8
.zero2
    asl
    sta skyline+3,x
    ror skyline+4,x
    rol skyline+5,x
    txa
    sec
    sbc #6
    tax
    bpl .row2
    rts

; ----------------------------------------------- what to draw, and where
PlaceThings SUBROUTINE
    ldx #0
    stx tmp2                ; the top of the one before
    stx top
    dex
    stx event
    stx end
    lda bendNow             ; how far the track bends, for every row
    sec
    sbc #10
    sta sign
    bcs .bent
    eor #$FF
    adc #1
.bent
    tay
    lda BendLo,y
    sta picPtr
    lda BendHi,y
    sta picPtr+1
    ldx #0
.thing
    lda kind,x
    beq .next
    lda far,x
    cmp #FAR_Z+1
    bcs .next
    tay
    lda RowOf,y
    sta fine                ; the row it stands on
    bmi .low
    cmp tmp2                ; room above the one before?
    bcc .next
.low
    tay
    bpl .onScreen
    ldy #0
.onScreen
    sty delay               ; the same, but never below the screen
    lda SizeOf,y
    ldy kind,x
    clc
    adc KindAt-1,y
    tay                     ; which picture
    lda fine
    clc
    adc PicHigh,y
    beq .next
    bpl .seen
.next
    inx
    cpx #4
    bne .thing
    rts
.seen
    stx tmp
    ldx event
    inx                     ; which place in the list
    stx event
    sta LISTW+L_TOP,x
    adc #CROWD              ; the carry is a borrow at most: see .low
    sta tmp2
    lda PicPtr,y
    sec
    sbc fine
    sta LISTW+L_PTR,x
    lda PicSize,y
    sta LISTW+L_SIZE,x
    lda PicPage,y
    sta LISTW+L_PAGE,x
    clc
    adc #2                  ; the colours are two pages on
    sta LISTW+L_PAGE2,x
    lda PicHalf,y
    sta skyPtr              ; borrowed until the picture starts
    lda fine
    beq .never
    bmi .never
    sec
    sbc #1
    .byte $2C               ; skip the next instruction
.never
    lda #$FF
    sta LISTW+L_END,x
    ; Across: the middle, the bend, the track, less half its width.
    ldx tmp
    lda where,x
    tax
    ldy delay
    lda (picPtr),y
    bit sign
    bpl .right
    eor #$FF
    clc
    adc #1
.right
    clc
    adc #CENTRE-FIRSTX
    sec
    sbc skyPtr
    dex
    beq .middle
    bmi .leftLane
    clc
    adc Spread,y
    ldx #0                  ; missile 0 draws the right rail
    ldy rails               ; when missile 1 has the left one
    dey
    beq .laneDone
    bne .middle
.leftLane
    sec
    sbc Spread,y
    ldx #0                  ; and otherwise the left one
    ldy rails
    dey
    bne .laneDone
.middle
    ldx #2                  ; its rail shows behind this
.laneDone
    stx skyPtr
    ldy #$FF
    cmp #75                 ; five steps at once
    bcc .near
    sbc #75
    ldy #4
.near
    sec
.div
    iny
    sbc #15
    bcs .div
    adc #15                 ; what is left, 0 to 14
    tax
    lda FineOf,x
    ora skyPtr
    ldx event
    sta LISTW+L_FINE,x
    tya
    sta LISTW+L_DELAY,x
    ldx tmp
    jmp .next
KindAt  .byte 0,7,14,21,28,35,42
FineOf  .byte $70,$60,$50,$40,$30,$20,$10,$00,$F0,$E0,$D0,$C0,$B0,$A0,$90

; The three rails at the horizon.
PlaceRails SUBROUTINE
    lda bendNow
    sec
    sbc #10
    php
    bcs .pos
    eor #$FF
    adc #1
.pos
    asl
    asl                     ; four dots a step
    plp
    bcs .right
    eor #$FF
    adc #1
.right
    clc
    adc #CENTRE+RAILFIX
    sta tmp
    ldy rails
    clc
    adc BallAt-1,y
    ldx #4                  ; the ball
    jsr Place
    lda tmp
    clc
    adc Missile0At-1,y
    ldx #2
    jsr Place
    lda tmp
    clc
    adc Missile1At-1,y
    ldx #3
    jsr Place
    lda #SCOREX
    ldx #0
    jsr Place
    lda #SCOREX+8
    ldx #1
    jsr Place
    sta WSYNC
    sta HMOVE
    ldx #6
.settle
    dex
    bne .settle
    sta HMCLR
    rts
RAILFIX = 4
Missile1At .byte <-4, 0, 4
BallAt     .byte 0, 4, 0
Missile0At .byte 4, <-4, <-4
SCOREX  = 60

    ALIGN 64
Place SUBROUTINE                       ; object X at A
    sec
    sta WSYNC
.div
    sbc #15
    bcs .div
    IF >.div != >*
    ERR
    ENDIF
    eor #7
    asl
    asl
    asl
    asl
    sta HMP0,x
    sta RESP0,x
    rts

; --------------------------------------------------- everything it reads
Pointers SUBROUTINE
    ldx #10
    lda #>DIGITS_AT
.hi
    sta digit+1,x
    dex
    dex
    bpl .hi
    ; The coins on one frame and the distance on the next, to save time.
    lda frame
    lsr
    bcs .distance
    lda coins
    ldx #0
    jsr TwoDigits
    lda #80                 ; the coin
    sta digit+4
    ; At the end of a very long run, by turns: all four figures of how far.
    lda state
    cmp #2
    bne .counted
    lda again
    bne .counted
    bit frame
    bvc .counted
    lda distHi
    and #$F0
    beq .counted
    lsr
    sta digit+4
    lda #88                 ; nothing
    sta digit
    sta digit+2
    bne .counted

.distance
    lda distHi
    and #$0F
    asl
    asl
    asl
    sta digit+6
    lda distLo
    ldx #8
    jsr TwoDigits
.counted

    lda bendNow
    tax
    lda TurnLo,x
    sta turnPtr
    lda TurnHi,x
    sta turnPtr+1

    ; The runner: which picture, how high.
    lda #0
    sta mirror
    ldy #3
    lda state
    cmp #2
    beq .pose
    dey
    lda height
    bne .pose
    lda stride
    lsr
    lsr
    lsr
    lsr
    and #3
    lsr                     ; two poses, and the same two in a mirror
    tay
    bcc .same
    tya
    eor #1
    tay
.same
    lda stride
    and #$20
    beq .pose
    lda #8
    sta mirror
.pose
    lda height
    clc
    adc #FEET
    sta tmp
    lda FrameLo,y
    sec
    sbc tmp
    sta runPtr
    lda FrameHi,y
    sbc #0
    sta runPtr+1
    lda #<[COLOURS_AT+COLOUR0]
    sec
    sbc tmp
    sta colB
    lda #>[COLOURS_AT+COLOUR0]
    sbc #0
    sta colB+1
    lda rails
    cmp #1
    beq .railRight
    ; The rail that shares the runner's colour is on the left. Its colour comes
    ; first and the runner's second, unless the runner is there, and hides it.
    lda runX
    cmp #CENTRE-12
    bcs .rail
    lda colB
    sta colA
    lda colB+1
    sta colA+1
    rts
.rail
    lda #<[COLOURS_AT+COLOUR0+16]
    sta colA
    lda #>[COLOURS_AT+COLOUR0+16]
    sta colA+1
    rts
.railRight                  ; the same the other way about
    lda colB
    sta colA
    lda colB+1
    sta colA+1
    lda runX
    cmp #CENTRE-5
    bcs .hidden
    lda #<[COLOURS_AT+COLOUR0+16]
    sta colB
    lda #>[COLOURS_AT+COLOUR0+16]
    sta colB+1
.hidden
    rts

TwoDigits SUBROUTINE
    pha
    and #$F0
    lsr
    sta digit,x
    pla
    and #$0F
    asl
    asl
    asl
    sta digit+2,x
    rts
FrameLo .byte <[RUNNER_AT+FRAME0],<[RUNNER_AT+FRAME1],<[RUNNER_AT+FRAME2],<[RUNNER_AT+FRAME3]
FrameHi .byte >[RUNNER_AT+FRAME0],>[RUNNER_AT+FRAME1],>[RUNNER_AT+FRAME2],>[RUNNER_AT+FRAME3]
