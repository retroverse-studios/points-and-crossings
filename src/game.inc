; The game: everything that happens while nothing is being drawn.

FIRSTX  = 20                ; the furthest left player 1 can be put
BOLTTIME = 150              ; five seconds
STARPRICE = $50             ; coins for a star
CLEAR   = 12                ; high enough to go over anything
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
    lda #43
    sta TIM64T
    jsr Random
    inc frame
    jsr Control
    jsr Meet
    jsr Appear
    jsr PickRail
    lda place               ; three banks for each place, from bank 2
    asl
    adc place
    adc rails
    adc #1
    sta bank
    jsr PlaceThings
    jsr PlaceRails
    jsr Pointers
    ; At the bottom: the place's name on the start screen, then the stars, and
    ; at the end GAME OVER.
    lda stars
    ldx state
    bne .playing
    lda place
    clc
    adc #5
.playing
    cpx #2
    bne .strip
    ldx again
    bne .strip
    lda #4
.strip
    ldx bolt                ; say so when it starts
    cpx #BOLTTIME-40
    bcc .noBolt
    lda #5+PLACES
.noBolt
    sta strip
    jmp ToSounds
AfterSounds
.vwait
    lda INTIM
    bne .vwait
    jmp ToTop

AfterPicture SUBROUTINE
    sta WSYNC               ; so the wait always ends at the same place in a line
    lda #36
    sta TIM64T
    jsr Travel
    jmp ToGround
AfterGround
.owait
    lda INTIM
    bne .owait
    jmp Frame

Random SUBROUTINE
    lda rnd
    asl
    rol rnd2
    bcc .r
    eor #$2D
.r
    sta rnd
    rts

; ----------------------------------------------------------------- control
Begin SUBROUTINE                       ; a new run
    ldx #3
    lda #0
.none
    sta kind,x
    dex
    bpl .none
    sta coins
    sta distLo
    sta distHi
    sta distSub
    sta jump
    sta fly
    sta bolt
    sta stars
    sta again
    sta sndTime
    sta pending
    sta runLeft
    lda chosen
    cmp look
    beq .here
    jsr Show
.here
    lda #1
    sta state
    sta lane
    lda #$40
    sta speedLo
    lda #1
    sta speed
    lda #60
    sta gap
    lda #10
    sta bendTo
    rts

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

Control SUBROUTINE
    lda SWCHB
    lsr
    bcs .noReset
    lda SWCHA
    sta held
    jmp Begin
.noReset
    ; What is pressed now, and was not last frame? Bits as in SWCHA (0 is
    ; pressed), with the button put in bit 0.
    lda SWCHA
    ora #$0F
    bit INPT4
    bmi .noButton
    and #$FE
.noButton
    tax                     ; now
    eor #$FF
    and held                ; pressed now, not pressed then
    stx held
    sta tmp
    lda state
    beq .waiting
    cmp #2
    beq .crashed
    ; Running.
    lda tmp
    bpl .notRight
    ldx lane
    cpx #2
    beq .notRight
    inc lane
.notRight
    asl
    bpl .notLeft
    ldx lane
    beq .notLeft
    dec lane
.notLeft
    lda jump
    ora fly
    bne .inAir
    lda tmp
    and #$11                ; up, or the button
    beq .inAir
    lda #JUMPTIME
    sta jump
    lda #2
    ldx #14
    jsr Sound
.inAir
    rts
.crashed
    lda wait
    beq .waiting
    dec wait
    bne .still
    lda again
    beq .still
    ; Up again, with the track clear.
    ldx #3
    lda #0
.sweep
    sta kind,x
    dex
    bpl .sweep
    sta again
    sta pending
    sta runLeft
    lda #60
    sta gap
    lda #1
    sta state
.still
    rts
.waiting
    ; The start screen: left and right for the place, up and down for day or
    ; night, and the button to go.
    lda tmp
    lsr
    bcc .noFire
    jmp Begin
.noFire
    ldx chosen
    asl tmp
    bcc .notNext
    inx
    inx
    cpx #PLACES*2
    bcc .pick
    txa
    sbc #PLACES*2           ; the carry is set
    tax
    bpl .pick
.notNext
    asl tmp
    bcc .notBack
    dex
    dex
    bpl .pick
    txa
    clc
    adc #PLACES*2
    tax
    bpl .pick
.notBack
    lda tmp
    and #$C0                ; what were up and down
    beq .no
    txa
    eor #1
    tax
.pick
    stx chosen
    lda #0
    sta state
    sta pending
    sta runLeft
    sta kind
    sta kind+1
    sta kind+2
    sta kind+3
    lda #30
    sta gap
    lda #1
    sta lane
    txa
    jmp Show
.no
    rts

; A = sound, X = how long
Sound SUBROUTINE
    sta snd
    stx sndTime
    rts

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
    and #$0F
    sta distHi
    cld
    lda speed
    cmp #2
    bcc .faster
    lda speedLo
    cmp #$C0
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
    rts

; Has the runner met the nearest thing? The next one is always too far behind
; it to matter yet.
Meet SUBROUTINE
    lda state
    cmp #1
    bne .none
    ldx #0
    lda kind,x
    beq .none
    lda far,x
    cmp #RUNNER_Z+3
    bcs .none
    cmp #RUNNER_Z-5
    bcc .none
    ldy kind,x
    cpy #TRAIN
    bne .close
    cmp #RUNNER_Z+1         ; a train has to be right on top of you
    bcs .none
.close
    ; On the same track? By where the runner is, not where they are going.
    ldy where,x
    lda runX
    sec
    sbc LaneX,y
    bcs .pos
    eor #$FF
    adc #1
.pos
    cmp #14
    bcs .none
    ldy height
    lda kind,x
    cmp #COIN
    beq .coin
    cmp #AIRCOIN
    beq .airCoin
    cmp #RAMP
    beq .ramp
    cmp #BOLT
    beq .coin
    cpy #CLEAR
    bcs .none
    cmp #FENCE
    bne .crash
    cpy #4                  ; high enough to clear a barrier?
    bcs .none
.crash
    lda #2
    sta state
    lda stars
    beq .last
    dec stars
    inc again
.last
    lda #45
    sta wait
    lda #0
    sta jump
    sta fly
    sta bolt
    sta height
    lda #3
    ldx #40
    jmp Sound
.none
    rts
.ramp
    cpy #6                  ; above it already
    bcs .miss
    lda fly
    bne .miss
    sta jump
    lda #FLIGHT
    sta fly
    lda #4
    ldx #24
    jmp Sound
.airCoin
    cpy #8                  ; the top of a jump will do
    bcs .take
    rts
.coin
    lda fly                 ; from a ramp you go right over it
    beq .take
    cpy #8
    bcs .miss
.take
    lda kind,x
    ldy #0
    sty kind,x              ; the list closes up on the next frame
    cmp #BOLT
    bne .money
    lda #BOLTTIME
    sta bolt
    lda #5
    ldx #30
    jmp Sound
.money
    sed
    clc
    lda bolt
    beq .single
    sec                     ; two at a time
.single
    lda coins
    adc #1
    cmp #STARPRICE
    bcc .counted
    ldy stars               ; enough for a star, if there is room for one
    cpy #3
    bcs .full
    inc stars
    sbc #$49                ; the carry is clear, so 50: what is left over
    sta coins
    cld
    lda #4
    ldx #24
    jmp Sound
.counted
    sta coins
.full
    cld
    lda #1
    ldx #8
    jmp Sound
.miss
    rts

LaneX    .byte CENTRE-43,CENTRE-8,CENTRE+27
BendPick .byte 0,3,6,10,10,14,17,20
JUMPTIME = 26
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
TownEnd .byte 17,35,53,71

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

; ------------------------------------------------------ what comes along
Appear SUBROUTINE
    lda state
    cmp #2                  ; on the start screen things go by as well
    beq .out
    lda gap
    sec
    sbc step
    sta gap
    beq .now
    bcc .now
.out
    rts
.now
    lda #1
    sta gap
    ; Behind the last thing. An earlier place can be empty for a frame when a
    ; coin is picked up, but the list has to stay in order of distance.
    ldx #3
    lda kind,x
    beq .find
    rts
.find
    lda kind-1,x
    bne .free
    dex
    bne .find
.free
    lda #FAR_Z+6
    sta far,x
    lda pending
    beq .noTrain
    lda #0
    sta pending
    lda #TRAIN
    sta kind,x
    lda runLane
    sta where,x
    lda #48
    sta gap
    rts
.noTrain
    ; Leave the track clear when one place gives way to the next, so that no
    ; train turns into an elephant on its way.
    lda state
    beq .carryOn
    lda distLo
    cmp #$91
    bcc .carryOn
    lda #1
    sta gap
    lda #0
    sta runLeft
    rts
.carryOn
    lda runLeft
    beq .choose
    jmp .coins
.choose
    lda rnd
    lsr
    lsr
    lsr
    and #3
    tay
    lda Lanes,y
    ldy state
    bne .lane
    cmp lane                ; nobody gets hurt on the start screen
    bne .lane
    eor #1                  ; the middle track becomes the left one
.lane
    sta runLane
    lda rnd2
    and #15
    tay
    lda Choices,y
    cmp #TRAIN
    bne .notFast
    inc pending             ; leave the track clear ahead of a train
    lda #90
    sta gap
    rts
.notFast
    cmp #BOLT
    bne .notBolt
    ; Never on your own track, and with a barrier behind it. Only one at a time.
    lda bolt
    bne .coinsThen
    lda state
    beq .coinsThen
    lda lane
    eor #2                  ; the far side
    cmp #3
    bne .far
    lda #0                  ; from the middle, the left
.far
    sta runLane
    lda #1
    sta runLeft
    lda #0
    sta runMask
    lda #FENCE
    sta runKind
    lda #44
    sta gap
    lda #BOLT
    bne .put
.coinsThen
    lda #COIN
.notBolt
    cmp #COIN
    beq .newCoins
    cmp #RAMP
    bne .one
    lda #3                  ; and three coins after it
    sta runLeft
    lda rnd
    cmp #85
    lda #COIN               ; one time in three on the track,
    bcc .low
    lda #AIRCOIN            ; or else in the air
.low
    sta runKind
    lda #0
    sta runMask
    lda #36
    sta gap
    lda #RAMP
    bne .put
.one
    ldy #48
    sty gap
.put
    sta kind,x
    lda runLane
    sta where,x
    rts
.newCoins
    sta runKind
    lda rnd
    and #1
    adc #4                  ; the carry is set: 5 or 6
    sta runLeft
    lda rnd2
    lsr
    lsr
    lsr
    lsr
    and #7
    tay
    lda Patterns,y
    ldy state               ; straight ones only on the start screen, where
    bne .pattern            ; the runner cannot pick them up
    tya
.pattern
    sta runMask
    asl
    bpl .coins
    lda #AIRCOIN            ; hops: in the air, with no ramp
    sta runKind
.coins
    ldy #36
    bit runMask
    bvc .notHops
    ; A jump each, however fast: 32 frames from one to the next.
    lda rateLo
    lsr
    lsr
    lsr
    ldy rate
    clc
.add
    adc #32
    dey
    bne .add
    tay
.notHops
    dec runLeft
    bne .more
    ldy #56                 ; time to land
.more
    sty gap
    lda runKind
    sta kind,x
    lda runLane
    sta where,x
; Where the next coin goes. The low bits of runMask turn one track into the one
; beside it: 1 swaps left and middle, 3 swaps middle and right. 0 stays. With
; bit 7 it goes on across to the far side, and back.
NextLane
.again
    lda runLane
    eor runMask
    and #3
    cmp #3                  ; there is no such track: go the other way
    beq .turn
    sta runLane
    cmp #1
    bne .there
    bit runMask
    bpl .there
    clc
.turn
    lda runMask
    eor #2
    sta runMask
    bcs .again
.there
    rts
Patterns .byte 0,0,1,3,$81,$83,$40,$40
Choices .byte COIN,RAMP,SLOW,TRAIN,FENCE,TRAIN,COIN,RAMP,COIN,BOLT,SLOW,TRAIN,FENCE,TRAIN,COIN,RAMP
Lanes .byte 0,1,2,1

; Which rail should missile 1 draw? It takes the colour of trains and coins,
; so the one that is under a train, or else under the nearest thing. When a
; train is on its way its rail flashes, before the train can be seen.
PickRail SUBROUTINE
    lda state
    cmp #2
    beq .plain
    ldx #0
.look
    lda kind,x
    cmp #TRAIN
    beq .train
    inx
    cpx #4
    bne .look
    ldy runLane
    lda pending
    bne .flash
    lda kind
    beq .plain              ; nothing at all: leave it as it is
    ldy where
    iny
    sty rails
.plain
    lda #RAIL
    sta warn
    rts
.train
    ldy where,x
.flash
    iny
    sty rails
    lda frame
    and #8
    beq .plain
    lda #$46
    sta warn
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
    cmp #>PICS_AT           ; the colours are two pages on,
    bcs .two
    adc #4                  ; or for the bolt five
.two
    adc #1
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
    bne .counted
.distance
    lda distHi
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
TurnLo SUBROUTINE
N SET 0
    REPEAT 21
    .byte <[TURN_AT+N]
N SET N+65
    REPEND
TurnHi SUBROUTINE
N SET 0
    REPEAT 21
    .byte >[TURN_AT+N]
N SET N+65
    REPEND
