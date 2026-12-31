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

- An ordinary 64K cartridge with 128 bytes of extra memory (EF with a Superchip). No helper processor.
- NTSC, 262 lines on every frame.
- **Nothing flickers.** If two things cannot be drawn on the same lines, the nearer one is drawn and the other waits until there is room.

## 4. The picture

190 lines, from the top:

| Lines | What |
|---|---|
| 12 | Coins and distance |
| 17 | Sky |
| 18 | Skyline, in playfield blocks |
| 1 | The horizon |
| 130 | The track, 65 rows of two lines |
| 12 | The strip: stars, or words |

**The rails.** One line for each track. Two are missiles and one is the ball. Every two lines each gets a sideways nudge, which is the sum of two numbers: one that spreads the tracks apart as they get closer, always the same, and one that bends all three together. There are 21 bends, from hard left to hard right, and the game moves through them one at a time.

**The speed.** The ground is bands of two colours. Each row knows how far away it is. Adding how far you have run says which colour it is this frame. The bands are worked out before the picture is drawn and kept in the extra memory. The far rows hardly change, so half of them are worked out on one frame and half on the next.

**The runner** is player 0, 8 dots wide at double width, 16 rows tall, with a colour on every row.

**Everything else** is player 1: coins, barriers and trains. It is moved between one thing and the next on the way down the screen, so there can be several, one above another and never side by side. Each is drawn at several sizes. A train goes from 8 dots wide to 32.

**Shared colours.** A missile has the colour of its player, so a rail can take on colours that are not its own. This is a rule of the console, and careful timing only gets round part of it.

- **Missile 1 goes with the trains and coins.** So it draws the rail that the train is on. Behind the train nobody sees it, and in front of the train it flashes dark red and white as a warning, so that it shows without telling red from green. With no train about, it draws the rail under the nearest thing.
- **Missile 0 goes with the runner.** It draws a rail to one side, and its colour is changed twice on each line: once for the rail and once for the runner.
- **The ball** has a colour of its own.

Which object draws which rail is built into the drawing code, so there are three versions of it for each place, each in its own 4K. The game picks one on every frame:

| Train on | Missile 1 | Ball | Missile 0 |
|---|---|---|---|
| Left | left | middle | right |
| Middle | middle | right | left |
| Right | right | middle | left |

**Decoys.** Some colour still gets onto the wrong rail: a coin's, when it is not the nearest thing or a train is about, and a little of the runner's. Michael's decision is to keep it and make it part of the game. A coin throws a false glint on another rail, and the player learns to look for the coin. The manual should say so.

## 5. Distance

A thing `z` away is drawn at `2762 / (z + 21)` lines below the horizon. The runner's feet are at 110. All sizes and positions come from this, in `tools/tables.py`, and the program only looks them up.

## 6. As built, 2026-12-30

- Everything in section 2 is in. Day and night were added, because they fitted: every hundred, the new colours come down the track from the horizon.
- The left 8 dots are black all the way down. The console does that on any line where something is nudged, so every line is, to keep the edge straight. The middle of the track is dot 84, the middle of what is left.
- A thing needs three rows free above it before the next can be drawn. When there is no room the further one waits. Trains are given a clear stretch ahead of them, so they never catch up with anything.
- Free, in bytes: about 677 in the game's bank, 276 in the bank for the sky and the ground, 2,248 in the bank for the rules and the sounds, 83 in the bank for words, and 11 of memory for the stack and anything new. The pictures of a place fill 381 of their 384 rows.
- A train's rail flashes red for at least half a second before the train appears, and until it has gone by. Trains gain half a step a frame on the ground.

**Known faults**

- The second coin in the air appears late, when there is room to draw it above the first.
- On some bends a rail wobbles by one dot from row to row, because its two nudges are rounded separately.

Trains are drawn from the front only. Michael says that is fine.

## 7. The places

The horses and coaches of test 3 are gone. From the front a coach was a red block 8 dots wide, and it was not different enough. Bold shapes read better than true ones, and anything that stands on the track is now seen from the side.

A place changes the pictures, the runner's clothes, the ground, the sky, the skyline and the sounds. Sizes, speeds and rules stay the same. They are all in `PLACES` in `tools/tables.py`.

| Place | Comes at you, with a red rail | Stands on the track | To jump |
|---|---|---|---|
| City | Train | Person | Barrier |
| Safari | Elephant | Zebra | Log |
| Water | Speedboat | Octopus | Shark |
| Mountain | Skier | Snowman | Log |
| Space | Flying saucer | Alien | Barrier |

On the water the runner is on skis, and the sailing boats are on the horizon. On the mountain it is rock and snow by day. At night the northern lights are out, and the snow is green with them. Snow that is all white would hide the rails.

A run changes from day to night at 50 and goes on to the next place at 100. Nothing new appears for the last few steps before that, so a train never turns into an elephant on its way.

**Ramps** are in every place. A ramp throws the runner 17 rows up, where a jump goes 11, and the flight is measured by distance, so it covers the same ground at any speed. High up, the runner clears anything.

**Two kinds of ramp.** Two times in three the three coins after a ramp are in the air. Otherwise they are on the track, and a runner who takes the ramp goes over them. The shadows tell which it is. Jumping the ramp, or going round it and coming back, gets the coins on the track. The top of an ordinary jump just reaches a coin in the air, as a reward for timing.

**Later, perhaps:** a train or an elephant close behind a ramp, so that flying is the way past.

**A coin in the air** is one tall picture: a coin, empty rows, and a shadow on the track. The shadow is what shows that it is floating. Without it the coin would look like one further away.

**Runs of coins.** Five or six at a time, in four patterns, equally often:

| Pattern | What it does |
|---|---|
| Straight | Stays on one track |
| Zigzag | Swaps between two tracks at every coin |
| Sweep | Goes across all three tracks and back |
| Hops | In the air with no ramp, one jump each. They are 32 frames apart at any speed, so one jump never gets two |

Every pattern can be collected in full at top speed, and it is meant to be hard. Missing coins is part of the game.

**Coins** are solid. The first ones had a hole close up and looked like Sonic's rings.

**Stars.** Fifty coins make a star, a second chance, and the count starts from nothing. Three stars at most: with three, the coins wait at 49. A crash with a star spends it. The runner lies there for the same moment, the track clears, and the run goes on at the same speed and distance. A crash without one ends the run.

**The lightning bolt** adds three quarters of a step a frame to the speed for five seconds, but never goes over 3.5, and coins count double. The strip says DOUBLE as it starts and the score flashes until it ends. It is always on a track the runner is not on, with a barrier behind it, and it comes about once in 15 seconds at full speed. A crash ends it. It is one blue, so that it is not taken for a coin, and drawn in the narrowest dots, so that it is tall and thin.

**Speed, places and laps.** Steps a frame, at the start and the end of each place:

| Place in the run | Starts | Ends |
|---|---|---|
| 1 | 1.25 | 2.02 |
| 2 | 1.56 | 2.34 |
| 3 | 1.88 | 2.65 |
| 4 | 2.19 | 2.96 |
| 5 | 2.50 | 3.00 |
| 6 and after, where LAP 2 begins | 2.63 | 3.00 |

So each place begins with a breath and ends faster than the one before, and 3 is the limit, or 3.5 with the bolt. Test 10 had limits of 3.25 and 4, and with more rolls of the dice about one train in 45 got through to a program with reactions of 0.4 seconds. The strip says the name of each new place, and LAP 2 to LAP 7 at every fifth.

**Distance** has three figures. After 999 it starts from nothing again, and at the end of the run all four figures take turns with the coins.

**The title page** is the game itself, with the name in playfield blocks where a run has its score, sky and skyline. The runner plays alone: goes after coins, ramps and the bolt, jumps what can be jumped, goes round the rest, and makes no sound. Nobody gets hurt there. The strip is the menu, one line of it at a time: PLAY, the place, DAY or NIGHT, SOUND or NO SOUND, COLOUR or CONTRAST. Up and down go through it, left and right change the line, and the button starts a run from all but the last. The last line is HOW TO PLAY.

**HOW TO PLAY** opens with the button, or the stick to a side. It is one page: the stick, the red rail, the ramp and its shadows, the bolt, and the stars, each with a small picture. It is a picture of 96 dots by 80 rows in the cartridge. Two lines make a row, the even strips of 8 dots on one and the odd strips on the other, so it does not flicker. Down shows a QR code: 29 squares each way, 4 dots wide and 6 lines high, black on white, drawn with the playfield. Anything goes back from the code to the page, and the button goes back to PLAY. The code holds a short address, `/M`, which sends a phone on to the manual. Short keeps the squares big and leaves room for correction, and the manual can move without a new cartridge.

**The report** opens with down after GAME OVER. It has ten rows: how far, coins, stars spent, jumps, ramps, bolts, and what ended the run. It is drawn with both sprites, three copies each, so it does not flicker. Down again shows a QR code, of the same size as the one for the manual, which the cartridge works out in about three black frames. It opens [the report page](https://reports.retroverse.studio/points-and-crossings/). `tools/report.py` says what the link holds: 175 bits, in 37 letters. During a run the counts take the last 26 bytes of the extra memory. When the report opens they move to where the picture keeps its pointers, because the squares of the code need the extra memory.

When something is picked up on the same frame that a new thing is due, the new thing waits one frame. Both together would take longer than there is before the picture.

Test 10 had a separate title page with three rails that crossed. Michael took it out, because nothing like it happens in the game.

**Contrast** paints the sky black and the ground black and dark blue, in every place. The things keep their colours. Each has some part at least four times as bright as the ground, and in full colour some have less than twice. The colour switch does the same, by being moved.

**The switches.** RESET starts a run. SELECT goes to the title page, and so does holding the button for two seconds as a run starts. Every switch can be done from the joystick.

**The strip** under the track is the menu on the title page. It shows the stars during a run, and GAME OVER at the end, by turns with REPORT and the lap. Its 12 lines came out of the sky.

**Room.** Each place takes two banks of 4K, one with the code for the left and the middle rail in red, and one for the right. The pictures and the bends fill every gap in them. Until test 12 it was three banks a place, and four places filled the cartridge. Now five places take ten banks, the game, the sky and the ground take three, and the report takes the one that was left. The rules and the sounds share a bank, with room for music. The last bank has the words, HOW TO PLAY and its code, and is full.

## 8. After the test

The game is feature complete as of 2026-12-31, with test 14. These were not needed for that, and wait for what playtesters say. In the order I would try them:

1. Running on the roofs of trains, reached by a ramp or a jump. The view would have to rise.
2. Things side by side, using player 0 above the runner.
3. Points: a lever on the track that sends a train, or you, onto another line. That would give the name a second meaning, and no game found so far does it.
4. Music.

## 9. Ideas for variety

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
