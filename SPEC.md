# Points & Crossings: the plan

## 1. The game

You run along a railway, into the screen, and never stop. There are three tracks. Change tracks, jump, pick up coins, and do not get hit. It gets faster.

It has to feel **fast and smooth**. Nothing else matters until that is true, so a test cartridge comes first.

## 2. The test cartridge

**The question:** does running into the screen feel fast and smooth, and can you tell what is coming in time to do something about it?

**In it:**

- three tracks that bend left and right
- a skyline that slides the other way as you turn
- a runner who changes tracks and jumps
- coins, in runs along one track
- low barriers, which have to be jumped or gone round
- trains coming the other way, which have to be gone round
- speed that builds up
- a count of coins and of distance
- simple sounds

**Not in it:** running on roofs, a title screen, options, music, power-ups, a pursuer.

**Controls:**

| | |
|---|---|
| Left, right | Move one track over |
| Up, or fire | Jump |
| Fire | Start, and start again after a crash |
| RESET | Start again at any time |

Every console switch the finished game uses will also be reachable from the joystick.

## 3. The machine

- An ordinary 8K cartridge with 128 bytes of extra memory (F8 with a Superchip). No helper processor.
- NTSC, 262 lines on every frame.
- **Nothing flickers.** If two things cannot be drawn on the same lines, the nearer one is drawn and the other waits until there is room.

## 4. The picture

192 lines, from the top:

| Lines | What |
|---|---|
| 14 | Coins and distance |
| 29 | Sky |
| 18 | Skyline, in playfield blocks |
| 1 | The horizon |
| 130 | The track, 65 rows of two lines |

**The rails.** One line for each track. The left one is missile 0, the middle one the ball, the right one missile 1. Every two lines each gets a sideways nudge, which is the sum of two numbers: one that spreads the tracks apart as they get closer, always the same, and one that bends all three together. There are 21 bends, from hard left to hard right, and the game moves through them one at a time.

**The speed.** The ground is bands of two colours. Each row knows how far away it is. Adding how far you have run says which colour it is this frame. The bands are worked out before the picture is drawn and kept in the extra memory. The far rows hardly change, so half of them are worked out on one frame and half on the next.

**The runner** is player 0, 8 dots wide at double width, 16 rows tall, with a colour on every row.

**Everything else** is player 1: coins, barriers and trains. It is moved between one thing and the next on the way down the screen, so there can be several, one above another and never side by side. Each is drawn at several sizes. A train goes from 8 dots wide to 32.

**Shared colours.** A missile has the colour of its player.

- The left rail would take the colours of the runner's clothes. The colour is changed twice on each of those lines: rail first, then runner. When the runner is on the left track they cover the rail, and it does not matter.
- The right rail takes the colour of whatever is on player 1, on those lines. It looks a little like light on the rail. The test will show whether that is good enough.
- The left rail would show through a train on the left track, so it is turned off there.

## 5. Distance

A thing `z` away is drawn at `2762 / (z + 21)` lines below the horizon. The runner's feet are at 110. All sizes and positions come from this, in `tools/tables.py`, and the program only looks them up.

## 6. As built, 2026-12-30

- Everything in section 2 is in. Day and night were added, because they fitted: every hundred, the new colours come down the track from the horizon.
- The left 8 dots are black all the way down. The console does that on any line where something is nudged, so every line is, to keep the edge straight. The middle of the track is dot 84, the middle of what is left.
- A thing needs three rows free above it before the next can be drawn. When there is no room the further one waits. Trains are given a clear stretch ahead of them, so they never catch up with anything.
- Free: 375 bytes in the game's half of the cartridge, 230 in the picture's half, and 31 bytes of memory for the stack and anything new.

**Known faults**

- The right rail takes the colours of a train or coin beside it. It is easy to see next to a train.
- On some bends a rail wobbles by one dot from row to row, because its two nudges are rounded separately.
- A train that hits you is drawn from the front only. It has no sides and no carriages.

## 7. After the test

In the order I would try them, if the answer is yes:

1. Running on the roofs of trains, reached by a ramp or a jump. The view would have to rise.
2. Things side by side, using player 0 above the runner.
3. Points: a lever on the track that sends a train, or you, onto another line. That would give the name a second meaning, and no game found so far does it.
4. A title screen, options, music, and a report by QR code at the end.

## 8. Ideas for variety

Michael's, 2026-12-30, with what each would cost on this machine. Nothing here is agreed yet.

| Idea | Cost | How |
|---|---|---|
| Day and night | Very low | Another set of colours. At night a train's headlamp could show before the train does |
| Seasons | Very low | Colours again: blossom, green, gold, white. A new season for each stage |
| Fog | Low | Things appear closer, and the far ground fades to grey. It changes how the game plays |
| Rain, snow | Higher | The three rails use the objects that would draw the drops. A grey sky, sound, and a runner who slides a little when changing tracks could stand in |
| Trains, cars, bikes, other runners | Low | New pictures and a speed for each |
| A mixture, one kind to a track | Low | The model's favourite: a train is slow and wide, a car quicker, a bike narrow enough to jump. Each track then plays differently, and choosing a track is choosing a risk |
| Eras | Low | A stage for each: horses and coaches, steam, today's trains and cars, the future. The rules stay the same; the pictures, colours and sounds change |
| Horses | Low | They belong to the first era. A horse could jump the barriers as you do |

The test cartridge keeps its pictures, colours and speeds as tables, so that these can be added without changing the drawing code.
