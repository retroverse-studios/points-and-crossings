# Points & Crossings

A running game for the Atari 2600. Three railway tracks run into the screen and bend left and right, through a city, a safari, open water, the mountains and outer space. You run along them, change tracks, pick up coins, jump the barriers, fly off the ramps and keep out of the way of trains, elephants, speedboats, skiers and flying saucers.

**[Play it in your browser](https://points-and-crossings.retroverse.studio/)**, read [the manual](https://points-and-crossings.retroverse.studio/manual.html) or [the guide](https://points-and-crossings.retroverse.studio/guide.html), or print [the box, the labels and two posters](https://points-and-crossings.retroverse.studio/#print).

You cross from track to track, and collect points. *Points* are also what a railway calls its switches, and a *crossing* is where one track goes over another.

![The title page: the name over the game itself, playing on its own, and one line of the menu](shots/title.png)
![The city: somebody on the middle track, and the left rail red](shots/city.png)
![Safari: coins in the air after a ramp, each over its shadow](shots/safari.png)
![The water: a speedboat on the middle track, the runner on skis](shots/water.png)
![The mountains: a skier coming down the left track](shots/mountain.png)
![Space: a flying saucer on the left track](shots/space.png)
![Two stars in hand, at the bottom](shots/stars.png)
![A lightning bolt on the far track, with a log behind it](shots/bolt.png)
![The water with more contrast: black and dark blue, with everything else bright](shots/contrast.png)

**Status, 2026-12-31:** feature complete. The fourteenth test cartridge has everything that was planned for it, and now waits for playtesters and for a real console. It has a title page that plays the game by itself, five places by day and by night, ramps with coins in the air, stars for second chances, a page of rules with a QR code that opens the manual on a phone, and a report at the end of a run with a code that opens [a fuller one](https://reports.retroverse.studio/points-and-crossings/). There is a manual, a guide with hints, a box, labels and two posters. The plan is in [`SPEC.md`](SPEC.md), and the [journal](JOURNAL.md) tells how it goes.

## Playing it

The cartridge is [`cart/points-and-crossings-test-14.bin`](cart/points-and-crossings-test-14.bin). Open it in [Stella](https://stella-emu.github.io/), or build it and play it with `make run`.

| | |
|---|---|
| Up, down, on the title page | Go through the menu: PLAY, the place, day or night, the sound, the colours, HOW TO PLAY |
| Left, right, on the title page | Change the line you are on. On PLAY they change the place |
| Fire (space) | Starts a run, and starts another after a crash. On HOW TO PLAY it opens the page, where down shows the code for the manual |
| Left, right | One track over |
| Up, or fire | Jumps |
| Down, after GAME OVER | The report of the run. Down again shows a code for your phone |
| Left, right or up after GAME OVER | Back to the title page |
| RESET (F2, or Fn+F2 on a Mac laptop) | Starts again at any time |
| Fire held for two seconds as you start, or SELECT (F1, or Fn+F1) | Back to the title page |
| The colour switch | More contrast, the same as CONTRAST in the menu |

Pick up the coins. Jump the low things, or go round them. Go round everything else. The numbers at the top are coins, then distance.

| Place | Comes at you | Stays where it is | Low enough to jump |
|---|---|---|---|
| City | Trains | People | Barriers |
| Safari | Elephants | Zebras | Logs |
| Water | Speedboats | Octopuses | Sharks |
| Mountain | Skiers | Snowmen | Logs |
| Space | Flying saucers | Aliens | Barriers |

**Coins** come in runs. Some are straight, some zigzag between two tracks, some sweep right across and back, and some hang in the air and need a jump each. Nobody gets them all.

**Stars.** Every 50 coins make a star, and the coins count from nothing again. The stars are at the bottom, three at most. A crash uses one up and the run goes on. A crash without one ends the run, and the bottom of the screen says GAME OVER.

**The report** has how far you got, the coins, the stars you spent, the jumps, ramps and bolts, and what ended the run. Its QR code opens the whole story on a phone: the places you went through, and every crash there was room for. The numbers are in the link itself, and no server is sent them.

**The lightning bolt** makes you faster for five seconds, and every coin counts double. The score flashes while it lasts. It is never on your own track, and there is something to jump right behind it.

**Red rails.** A rail that flashes dark red and white has something fast coming on it. Get off it.

**Ramps.** Run onto one and it throws you into the air, high enough for the coins floating above the track, and high enough to clear anything. Each of those coins has a shadow on the track under it. Look past the ramp before you take it: sometimes the coins behind it have no shadow. Those are on the track, and from the ramp you fly right over them. Jump the ramp, or go round it and come back.

**Decoys.** A coin can throw a false glint on another rail, level with itself. The glint is worth nothing. Look for the coin.

**On the way.** Night falls after 50, and at 100 you are in the next place. If you start at night, it is the other way about. Each place starts a little slower than the last one ended, and faster than the last one started. After five places you are back where you began, and that is a lap: LAP 2, LAP 3 and so on. By the end of the first lap it goes as fast as it ever will.

**Contrast.** Choose CONTRAST in the menu, and the ground and the sky turn black and dark blue in every place, so that things stand out by brightness and not by colour. It is there for anybody who finds colours hard to tell apart, or has a dim screen.

## How it is built

An ordinary 64K cartridge with a Superchip, which is 128 bytes of extra memory. There is no helper processor in it. It needs [dasm](https://dasm-assembler.github.io/) and Python 3 to build, and Node for the tests.

    make
    npm install
    make -j8 test

- `src/game.inc` runs the game. `src/top.inc` draws the score and the sky, and `src/track.inc` draws the track. The track is built three times for each place, one for each track a train can be on. `src/sky.asm` colours the ground, and `src/rules.inc` has the rules, the menu and the sounds.
- `tools/tables.py` works out where everything goes, and holds the pictures and the colours. Change them there. `tools/how.py` has the words of HOW TO PLAY, and `tools/qr.py` makes its code. `tools/report.py` says what the report's link holds and has its words, and `src/report.asm` shows it.
- `tools/runs.mjs` plays whole runs by program, for the [report page](https://github.com/retroverse-studios/reports) to show.
- `tests/play.mjs` plays the cartridge and checks it.
- `look/` has the sheets of things to dodge that the places were chosen from.
- `MANUAL.md` and `GUIDE.md` are the manual and the hints. `tools/measure.mjs` measures the numbers in the guide.
- `site/` is the web page, and `make site` makes everything in it again: the pictures of the screen, the posters, the box, the labels and the document pages. `make page` plays the cartridge on the page and checks it. They need the studio's `landing-kit` and `trailerwright` in the folders beside this one, and Chrome.
- `site/M.html` is where the code in the cartridge leads. It sends a phone on to the manual. Cartridges depend on that address, so it has to stay.
- `art/` has the two paintings, with their words.

## Inspired by

*Subway Surfers*, *Enduro*, *Sonic the Hedgehog* and *Super Mario Bros.*, and the people who made runners for this console before. [`ACKNOWLEDGEMENTS.md`](ACKNOWLEDGEMENTS.md) says what came from each.

## Who made this, and how

Points & Crossings is made with the help of generative AI models, under the direction of Michael Borck. [`AI-USE.md`](AI-USE.md) says which parts, and how the work is checked.

## Licence

The code and the cartridge are MIT: see [`LICENSE`](LICENSE). The writing and pictures are CC BY-NC-SA 4.0: see [`LICENSE-DOCS`](LICENSE-DOCS).
