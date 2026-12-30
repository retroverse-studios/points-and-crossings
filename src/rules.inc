; The rules: what the stick does, what the runner meets, what comes along, and
; the sounds. Run once a frame, before anything is put in its place.

Rules SUBROUTINE
    jsr Random
    jsr Control
    lda state
    cmp #3                  ; a page to read: nothing happens
    bcc .play
    jsr Switches
    jmp .hush
.play
    jsr Meet
    ; Time is short on a frame when something appears, so what can wait does.
    lda state
    cmp #2                  ; on the start screen things go by as well
    bcs .idle
    lda gap
    sec
    sbc step
    sta gap
    beq .now
    bcs .idle
.now
    jsr Appear
    jmp .appeared
.idle
    jsr ChooseStrip
    jsr Switches
.appeared
    jsr PickRail
    jsr Sounds
    lda state               ; the title page keeps quiet, and so do the pages
    beq .hush
    bit options
    bvc .heard
.hush
    lda #0
    sta AUDV0
    sta AUDV1
.heard
    jmp FromRules

ChooseStrip SUBROUTINE
    lda stars
    ldx state
    beq .start
    dex
    bne .ended
    ; A new place says its name, and every fifth one is a lap.
    ldx level
    bne .later
    jmp .strip
.later
    cpx SEENR
    beq .same
    stx SEENW
    ldx STAGER              ; five places make a lap
    inx
    cpx #PLACES
    bcc .stage
    ldx LAPR
    inx
    stx LAPW
    ldx #0
.stage
    stx STAGEW
.same
    ldx distLo
    cpx #4
    bcs .strip
    lda STAGER
    beq .lap
.name
    lda place
    clc
    adc #S_NAME
    bne .strip
.lap
    lda LAPR
    cmp #7
    bcs .name
    adc #S_LAP-1
    bne .strip
.ended
    ldx again
    bne .strip
    bit frame               ; by turns: GAME OVER, REPORT, the lap if there was
    bvc .notReport          ; one, and REPORT
    lda #S_REPORT
    bne .strip
.notReport
    bpl .over
    lda LAPR
    bne .lap
.over
    lda #S_OVER
    bne .strip
.start
    ; The line of the menu.
    ldx wait
    beq .play
    dex
    beq .place
    dex
    beq .time
    lda options             ; bit 6 for the sound, bit 7 for the contrast
    dex
    beq .sound
    dex
    bne .how
    asl
    lda #S_COLOUR
    adc #0
    bne .menu
.sound
    asl
    asl
    lda #S_SOUND
    adc #0
    bne .menu
.how
    lda #S_HOW
    bne .menu
.play
    lda #S_PLAY
    bne .menu
.place
    lda place
    clc
    adc #S_PLACE
    bne .menu
.time
    lda night
    clc
    adc #S_DAY
.menu
    sta strip
    rts
.strip
    ldx bolt                ; say so when it starts
    cpx #BOLTTIME-40
    bcc .noBolt
    lda #S_DOUBLE
.noBolt
    sta strip
    rts

; ----------------------------------------------------------------- control
Begin SUBROUTINE                       ; a new run
    lda #0
    ldx #STATS-1
.count
    sta STATW,x
    dex
    bpl .count
    ldx #3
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
    sta level
    sta STAGEW
    sta LAPW
    sta SEENW
    sta wait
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

Control SUBROUTINE
    lda state
    cmp #4
    bne .usual
    ; Behind the report its code may be up, in the memory that has the ground's colours.
    ; Whatever is pressed goes back to the page first, for the two frames it takes to
    ; paint the ground again.
    lda wait
    beq .awake
    dec wait
    rts
.awake
    lda again
    beq .usual
    lda SWCHB
    and #3
    cmp #3
    bne .away
.usual
    lda SWCHB
    lsr
    bcs .noReset
    lda SWCHA
    sta held
    jmp Begin
.noReset
    ; What is pressed now, and was not last frame? Bits as in SWCHA (0 is
    ; pressed), with the button put in bit 0 and SELECT in bit 1.
    lsr
    lda #$0F
    bcs .noSelect
    lda #$0D
.noSelect
    sta tmp
    lda SWCHA
    and #$F0
    ora tmp
    bit INPT4
    bmi .noButton
    and #$FE
.noButton
    tax                     ; now
    eor #$FF
    and held                ; pressed now, not pressed then
    stx held
    sta tmp
    ldy state
    bne .started
    jmp .waiting
.started
    and #2
    bne .toTitle
    dey
    beq .running
    dey
    bne .page
    jmp .crashed
    ; HOW TO PLAY. From the rules down goes to the QR code, and anything else back
    ; to the title. From the code anything goes back to the rules.
.page
    lda tmp
    beq .stay
    dey
    bne .report
    ldx again
    bne .rules
    and #$20
    bne .code
.toTitle
    jmp .title
.code
    lda #1
    .byte $2C               ; skip the next instruction
.rules
    lda #0
    sta again
.stay
    rts
    ; The report. The button starts another run, down shows the code, and anything else
    ; goes to the title. From the code anything goes back to the report.
.report
    ldx again
    beq .shown
.away
    lda #0
    sta again
    lda #1
    sta wait
    rts
.shown
    lsr
    bcc .notRun
    jmp .begin
.notRun
    and #$10                ; down
    beq .title
    lda #0
    sta qStage
    inc again
    rts
.running
    ; Running. If the button that started the run is still down, two seconds of
    ; it go back to the title.
    lda wait
    beq .notHeld
    inc wait
    cmp #HOLD
    bcs .title
    txa
    lsr
    bcc .notHeld
    lda #0
    sta wait
.notHeld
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
    ldy #ST_JUMPS
    jsr Tens
    lda #2
    ldx #14
    jsr Sound
.inAir
    rts
.crashed
    lda wait
    beq .over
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
.over
    ; The button for another run, anything else for the title.
    lda tmp
    beq .still
    lsr
    bcs .begin
    and #$10                ; down: the report
    bne .toReport
.title
    lda #0
    sta wait
    sta bolt
    sta again
    jmp StartScreen
.toReport
    lda #0
    sta again
    sta sndTime
    lda #4
    sta state
    ldx #STATS-1            ; what was counted, out of the way of the code
.keep
    lda STATR,x
    sta rSave,x
    dex
    bpl .keep
    rts
.begin
    jsr Begin
    inc wait                ; see how long it is held
    rts
.waiting
    ; The menu. Up and down go through it, left and right change the setting, and
    ; the button starts a run from any line but the last.
    ldx wait
    lsr tmp
    bcs .button
    lda tmp                 ; everything is one bit further down now
    and #$11                ; down, or SELECT
    beq .notDown
    inx
    cpx #MENU
    bcc .moved
    ldx #0
.moved
    stx wait
    rts
.notDown
    lda tmp
    and #$08
    beq .notUp
    dex
    bpl .moved
    ldx #MENU-1
    bne .moved
.notUp
    lda tmp
    and #$60
    beq .no
    dex
    bmi .choose             ; on PLAY it goes to the places, and changes them
    beq .where
    dex
    beq .when
    cpx #MENU-3
    beq .open
    lda Setting-1,x
    eor options
    sta options
.no
    rts
.when
    lda chosen
    eor #1
    sta chosen
    jmp Show
.choose
    inc wait
.where
    asl tmp
    asl tmp                 ; right?
    lda chosen
    bcs .next
    adc #PLACES*2-3         ; back two is on eight
.next
    adc #1                  ; and the carry is set only for right: two on
    cmp #PLACES*2
    bcc .in
    sbc #PLACES*2
.in
    sta chosen
    jmp StartPlace
Setting .byte $40,$80
; HOW TO PLAY opens with the button, or the stick to a side.
.button
    cpx #MENU-1
    bne .begin
.open
    lda #3
    sta state
    rts

; One more of what is counted at Y, 15 at most. Ramps with their coins on the track
; have less room in the code, 7.
Count SUBROUTINE
    lda STATR,y
    cmp CountMost-ST_BOLTS,y
    bcs .full
    adc #1
    sta STATW,y
.full
    rts
CountMost .byte 15,15,7

; The same in two figures. After 99 come noughts and a carry, but the jumps stay at 99.
Tens SUBROUTINE
    lda STATR,y
    cpy #ST_JUMPS
    bne .add
    cmp #$99
    beq .stay
.add
    sed
    clc
    adc #1
    cld
    sta STATW,y
    rts
.stay
    clc
    rts

; The same with hundreds, for the two counts of coins. They stop at 999.
Coins SUBROUTINE
    jsr Tens
    bcc .done
    lda STATR+ST_HIGH
    cpy #ST_SEEN
    beq .seen
    cmp #$90
    bcs .full
    adc #$10
    bcc .put
.seen
    and #15
    cmp #9
    beq .full
    lda STATR+ST_HIGH
    adc #1                  ; the carry is clear
.put
    sta STATW+ST_HIGH
.done
    rts
.full
    lda #$99
    sta STATW,y
    rts

; Thing X is what the runner ran into. The first four are kept, with the place in the run.
Crashed SUBROUTINE
    ldy kind,x              ; 2, 3 or 4
    dey
    tya
    asl
    asl
    asl
    asl
    sta tmp2
    lda STATR+ST_CRASH
    and #15
    tax
    cmp #4
    bcs .enough
    asl
    tay
    lda level
    cmp #32
    bcc .near
    lda #31
.near
    sta STATW+ST_LOG,y
    lda distLo
    lsr
    lsr
    lsr
    lsr
    ora tmp2
    sta STATW+ST_LOG+1,y
.enough
    cpx #15
    beq .most
    inx
.most
    txa
    ora tmp2
    sta STATW+ST_CRASH
    rts

; A = sound, X = how long
Sound SUBROUTINE
    sta snd
    stx sndTime
    rts

; Has the runner met the nearest thing? The next one is always too far behind
; it to matter yet.
Meet SUBROUTINE
    lda state
    cmp #2
    bcs .none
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
    lda state               ; nobody gets hurt on the title page
    beq .none
    jsr Crashed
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
    bcs .none
    lda fly
    bne .none
    sta jump
    lda #FLIGHT
    sta fly
    ldy #ST_RAMPS           ; are its coins in the air, or on the track?
    lda kind+1
    cmp #COIN
    bne .good
    iny
.good
    jsr Count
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
    ldy #ST_BOLTS
    jsr Count
    lda #5
    ldx #30
    jmp Sound
.money
    ldx level
    cpx #10
    bcs .later
    lda STATR,x
    adc #1
    sta STATW,x             ; in this place: never as many as 64
.later
    ldy #ST_COINS
    jsr Coins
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

; ------------------------------------------------------ what comes along
Appear SUBROUTINE
    lda #1
    sta gap
    ; Behind the last thing. An earlier place can be empty for a frame when a
    ; coin is picked up, but the list has to stay in order of distance.
    ldx #3
    lda kind,x
    bne .wait
    ; Something was picked up in this frame, or a ramp taken? Then it waits for the
    ; next one, as both together take longer than there is.
    ldy kind
    bne .noHole
    ora kind+1
    ora kind+2
    bne .wait
.noHole
    lda fly
    cmp #FLIGHT
    bne .find
.wait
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
    ldy #ST_SEEN            ; one more that came along
    jsr Coins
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
    ; Dark red and white, so that it shows without telling red from green.
    lda frame
    and #8
    beq .light
    lda #$42
    .byte $2C               ; skip the next instruction
.light
    lda #$0E
    sta warn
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
    cpx #4
    beq .launch
    cpx #5
    beq .zap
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
.zap                        ; a crackle over a rising note
    and #3
    asl
    asl
    sta tmp
    lda sndTime
    lsr
    clc
    adc tmp
    sta AUDF0
    lda #4
    sta AUDC0
    lda #8
    sta AUDV0
    bne .second
.launch                     ; up and up
    sta AUDF0
    lda #12
    sta AUDC0
    lda #6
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
    ldy height
    bne .hush
    lda #8
    sta AUDC1
    lda place
    cmp #2
    beq .skis
    lda stride
    and #$0F
    cmp #4
    bcs .hush
    lda #20
    sta AUDF1
    lda #2
    sta AUDV1
    rts
.skis                       ; water going by
    lda #3
    sta AUDF1
    lda #1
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
    ldx place
    lda EngineC,x
    sta AUDC1
    lda frame
    and EngineBeat,x
    beq .up
    lda #1
.up
    clc
    adc EngineF,x
    sta AUDF1
    rts
; A train, heavy feet, an outboard motor, skis on snow, a hum.
EngineC    .byte 3, 8, 7, 8, 4
EngineF    .byte 12, 28, 18, 5, 20
EngineBeat .byte 4, 8, 2, 16, 2
    IF . - EngineC != 3*PLACES
    ECHO "a sound for each place is needed"
    ERR
    ENDIF
.hush
    lda #0
    sta AUDV1
    rts
