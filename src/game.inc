; The game: everything that happens while nothing is being drawn.

FIRSTX  = 20                ; the furthest left player 1 can be put
COIN    = 1
FENCE   = 2
TRAIN   = 3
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
    ldx #17
.town
    lda SkylineInit,x
    sta skyline,x
    dex
    bpl .town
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
    jsr Appear
    jsr PickRail
    jsr PlaceThings
    jsr PlaceRails
    jsr Pointers
    jsr Sounds
.vwait
    lda INTIM
    bne .vwait
    ldx rails
    jmp ToPicture

AfterPicture SUBROUTINE
    sta WSYNC               ; so the wait always ends at the same place in a line
    lda #36
    sta TIM64T
    jsr Travel
    jsr Ground_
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
    sta pending
    sta runLeft
    sta night
    sta nightAt
    sta sndTime
    sta speedLo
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
    rts
.waiting
    lda tmp
    and #1
    beq .no
    jmp Begin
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
    lda jump
    beq .ground
    dec jump
.ground
    lda state
    cmp #2
    bne .move
    lda #0
    sta step
    rts
.move
    clc
    lda stepLo
    adc speedLo
    sta stepLo
    lda speed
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
    rts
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
    ; Day turns to night, and back, every hundred.
    lda distLo
    bne .moved
    lda night
    eor #1
    sta night
    lda #65
    sta nightAt
    bne .moved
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
    ; Has the runner met it?
    ldx #0
    jsr Meet
    ldx #1
Meet SUBROUTINE
    lda kind,x
    beq .miss
    lda far,x
    cmp #RUNNER_Z+3
    bcs .miss
    cmp #RUNNER_Z-5
    bcc .miss
    ldy kind,x
    cpy #TRAIN
    bne .close
    cmp #RUNNER_Z+1         ; a train has to be right on top of you
    bcs .miss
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
    bcs .miss
    ldy jump
    lda Height,y
    tay
    lda kind,x
    cmp #COIN
    beq .coin
    cmp #TRAIN
    beq .crash
    cpy #4                  ; high enough to clear a barrier?
    bcs .miss
.crash
    lda #2
    sta state
    lda #45
    sta wait
    lda #0
    sta jump
    lda #3
    ldx #40
    jmp Sound
.coin
    lda #0
    sta kind,x              ; the list closes up on the next frame
    sed
    clc
    lda coins
    adc #1
    bcs .full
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
    cmp #1
    bne .out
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
    lda runLeft
    bne .coins
    lda rnd
    lsr
    lsr
    lsr
    and #3
    tay
    lda Lanes,y
    sta runLane
    lda rnd2
    and #7
    cmp #3
    bcc .newCoins
    cmp #5
    bcc .barrier
    inc pending             ; leave the track clear ahead of a train
    lda #90
    sta gap
    rts
.barrier
    lda #FENCE
    sta kind,x
    lda runLane
    sta where,x
    lda #48
    sta gap
    rts
.newCoins
    adc #3
    sta runLeft
.coins
    dec runLeft
    lda #COIN
    sta kind,x
    lda runLane
    sta where,x
    lda #40
    sta gap
    rts
Lanes .byte 0,1,2,1

; Which rail should missile 1 draw? It takes the colour of trains and coins,
; so the one that is under a train, or else under the nearest thing. When a
; train is on its way its rail flashes, before the train can be seen.
PickRail SUBROUTINE
    lda state
    cmp #1
    bne .plain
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
    lda #RAIL
    sta warn
    lda frame
    and #8
    beq .done
    lda #$46
    sta warn
.done
    rts

; ----------------------------------------------- what to draw, and where
PlaceThings SUBROUTINE
    ldy #0                  ; how many to draw
    sty tmp2                ; the top of the one before
    dey
    sty event
    sty end
    iny
    sty top
    lda #0
    sta count
    ldx #0
.thing
    lda kind,x
    bne .is
    inx
    cpx #4
    bne .thing
    rts
.hidden
.skip
    ldx tmp
    inx
    cpx #4
    bne .thing
    rts
.is
    stx tmp
    lda far,x
    cmp #FAR_Z+1
    bcs .skip
    tay
    lda RowOf,y
    sta fine                ; the row it stands on
    bmi .low
    cmp tmp2                ; room above the one before?
    bcc .skip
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
    ldx event
    inx                     ; which place in the list
    lda PicPtr,y
    sec
    sbc fine
    sta LISTW+L_PTR,x
    lda PicSize,y
    sta LISTW+L_SIZE,x
    lda fine
    clc
    adc PicHigh,y
    beq .hidden
    bmi .hidden
    sta LISTW+L_TOP,x
    clc
    adc #CROWD
    sta tmp2
    lda fine
    beq .never
    bmi .never
    sec
    sbc #1
    .byte $2C               ; skip the next instruction
.never
    lda #$FF
    sta LISTW+L_END,x
    lda PicHalf,y
    sta skyPtr              ; borrowed until the picture starts
    ; Across: the middle, the bend, the track, less half its width.
    lda bendNow
    sec
    sbc #10
    php
    bcs .pos
    eor #$FF
    adc #1
.pos
    tay
    lda BendLo,y
    sta picPtr
    lda BendHi,y
    sta picPtr+1
    ldy delay
    lda (picPtr),y
    plp
    bcs .right
    eor #$FF
    adc #1
.right
    clc
    adc #CENTRE
    sec
    sbc skyPtr
    sta skyPtr
    stx event
    ldx tmp
    lda where,x
    ldx event
    cmp #1
    beq .middle
    bcs .rightLane
    lda skyPtr
    sec
    sbc Spread,y
    sta skyPtr
    lda rails               ; missile 0 draws the left rail, but for 1
    cmp #1
    beq .middle
    lda #0
    beq .laneDone
.rightLane
    lda skyPtr
    clc
    adc Spread,y
    sta skyPtr
    lda rails               ; and then it draws the right one
    cmp #1
    bne .middle
    lda #0
    beq .laneDone
.middle
    lda #2
.laneDone
    sta LISTW+L_RAIL,x
    lda skyPtr
    sec
    sbc #FIRSTX
    ldy #$FF
    sec
.div
    iny
    sbc #15
    bcs .div
    adc #15                 ; what is left, 0 to 14
    stx event
    tax
    lda FineOf,x
    ldx event
    sta LISTW+L_FINE,x
    tya
    sta LISTW+L_DELAY,x
    jmp .skip
KindAt  .byte 0,7,14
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
    lda #>Digits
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
    lda #>Pics
    sta picPtr+1
    lda #>PicColours
    sta picCol+1

    ; The runner: which picture, how high.
    lda #0
    sta mirror
    ldy #3
    lda state
    cmp #2
    beq .pose
    dey
    lda jump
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
    ldx jump
    lda Height,x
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
    lda #<[RunnerColour+COLOUR0]
    sec
    sbc tmp
    sta colB
    lda #>[RunnerColour+COLOUR0]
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
    lda #<[RunnerColour+COLOUR0+16]
    sta colA
    lda #>[RunnerColour+COLOUR0+16]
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
    lda #<[RunnerColour+COLOUR0+16]
    sta colB
    lda #>[RunnerColour+COLOUR0+16]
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
FrameLo .byte <[Runner+FRAME0],<[Runner+FRAME1],<[Runner+FRAME2],<[Runner+FRAME3]
FrameHi .byte >[Runner+FRAME0],>[Runner+FRAME1],>[Runner+FRAME2],>[Runner+FRAME3]
TurnLo SUBROUTINE
N SET 0
    REPEAT 21
    .byte <[Turn0+N]
N SET N+65
    REPEND
TurnHi SUBROUTINE
N SET 0
    REPEAT 21
    .byte >[Turn0+N]
N SET N+65
    REPEND

; ------------------------------------------------------------- the ground
; Each row knows how far away it is. Add how far we have run, and one bit of
; the answer says which of the two colours it is. The new colours come down
; the track from the horizon when day turns to night.
    MAC BAND                ; the row X + {2}, in the colours of {1}
    lda Ground+{2},x
    adc tmp
    and #32
    bne .two
    lda BandA{1}+{2},x
    bcc .put
.two
    lda BandB{1}+{2},x
.put
    sta BANDW+{2},x
    ENDM
    MAC BANDS               ; five rows
    BAND {1},0
    BAND {1},1
    BAND {1},2
    BAND {1},3
    BAND {1},4
    ENDM

Ground_ SUBROUTINE
    lda cam
    asl
    ldy stepLo
    bpl .whole
    ora #1
.whole
    and #63
    sta tmp                 ; under 64, so the sums below never carry
    ; The far rows hardly change, so they take turns: half on each frame.
    ldx #60
    lda frame
    lsr
    bcc .five
    ldx #55
.five
    lda night
    cpx nightAt
    bcs .new                ; this row has changed over
    eor #1
.new
    clc
    and #1
    bne .dark
    BANDS 0
    jmp .step
.dark
    BANDS 1
.step
    cpx #30
    bcs .farOnes
    txa
    sbc #4                  ; the carry is clear: 5
    tax
    bcc .done
    jmp .five
.farOnes
    txa
    sbc #10
    cmp #30
    bcs .set
    lda #25
.set
    tax
    jmp .five
.done
    rts

; -------------------------------------------------------------- the sounds
Sounds SUBROUTINE
    lda sndTime
    beq .quiet
    dec sndTime
    ldx snd
    cpx #1
    beq .coin
    cpx #2
    beq .hop
    ; A crash: a noise that falls and fades.
    lsr
    lsr
    sta AUDV0
    eor #$0F
    sta AUDF0
    lda #8
    sta AUDC0
    bne .second
.coin
    ldx #9
    cmp #5
    bcs .low
    ldx #6
.low
    stx AUDF0
    lda #4
    sta AUDC0
    lda #6
    sta AUDV0
    bne .second
.hop
    clc
    adc #6
    sta AUDF0
    lda #12
    sta AUDC0
    lda #4
    sta AUDV0
    bne .second
.quiet
    sta AUDV0
.second
    ; Feet, or a train if one is close.
    lda state
    cmp #1
    bne .hush
    ldx #0
.look
    lda kind,x
    cmp #TRAIN
    beq .train
    inx
    cpx #4
    bne .look
    ldy jump
    bne .hush
    lda stride
    and #$0F
    cmp #4
    bcs .hush
    lda #8
    sta AUDC1
    lda #20
    sta AUDF1
    lda #2
    sta AUDV1
    rts
.train
    lda far,x
    lsr
    lsr
    lsr
    lsr
    eor #$0F
    sta AUDV1
    lda #3
    sta AUDC1
    lda frame
    and #4
    lsr
    lsr
    adc #12
    sta AUDF1
    rts
.hush
    lda #0
    sta AUDV1
    rts
