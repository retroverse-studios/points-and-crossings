# Points & Crossings

A running game for the Atari 2600. Three railway tracks run into the screen and bend left and right, through a city, a safari, open water and outer space. You run along them, change tracks, pick up coins, jump the barriers, fly off the ramps and keep out of the way of trains, elephants, speedboats and flying saucers.

*Points* are what a railway calls its switches, and *crossings* are where one track goes over another. They are also what you score and what you do.

![The city: somebody on the middle track, and the left rail red](shots/city.png)
![Safari: coins in the air after a ramp, each over its shadow](shots/safari.png)
![The water: a speedboat on the middle track, the runner on skis](shots/water.png)
![Space: a flying saucer on the left track](shots/space.png)
![Two stars in hand, at the bottom](shots/stars.png)
![A lightning bolt on the far track, with a log behind it](shots/bolt.png)

**Status, 2026-12-30:** the ninth test cartridge can be played. It has four places, by day and by night, ramps with coins in the air, and stars for second chances. The plan is in [`SPEC.md`](SPEC.md), and the [journal](JOURNAL.md) tells how it goes.

## Playing it

The cartridge is [`cart/points-and-crossings-test-9.bin`](cart/points-and-crossings-test-9.bin). Open it in [Stella](https://stella-emu.github.io/), or build it and play it with `make run`.

| | |
|---|---|
| Left, right, before you start | Choose the place: city, safari, water or space |
| Up, down, before you start | Choose day or night |
| Fire (space) | Starts, and starts again after a crash |
| Left, right | One track over |
| Up, or fire | Jumps |
| Left, right, up or down after a crash | Back to choosing |
| RESET (F2, or Fn+F2 on a Mac laptop) | Starts again at any time |

Pick up the coins. Jump the low things, or go round them. Go round everything else. The numbers at the top are coins, then distance.

| Place | Comes at you | Stays where it is | Low enough to jump |
|---|---|---|---|
| City | Trains | People | Barriers |
| Safari | Elephants | Zebras | Logs |
| Water | Speedboats | Octopuses | Sharks |
| Space | Flying saucers | Aliens | Barriers |

**Coins** come in runs. Some are straight, some zigzag between two tracks, some sweep right across and back, and some hang in the air and need a jump each. Nobody gets them all.

**Stars.** Every 50 coins make a star, and the coins count from nothing again. The stars are at the bottom, three at most. A crash uses one up and the run goes on. A crash without one ends the run, and the bottom of the screen says GAME OVER.

**The lightning bolt** makes you faster for five seconds, and every coin counts double. The score flashes while it lasts. It is never on your own track, and there is something to jump right behind it.

**Red rails.** A rail that flashes red has something fast coming on it. Get off it.

**Ramps.** Run onto one and it throws you into the air, high enough for the coins floating above the track, and high enough to clear anything. Each of those coins has a shadow on the track under it. Look past the ramp before you take it: sometimes the coins behind it have no shadow. Those are on the track, and from the ramp you fly right over them. Jump the ramp, or go round it and come back.

**Decoys.** A coin can throw a false glint on another rail, level with itself. The glint is worth nothing. Look for the coin.

**On the way.** Night falls after 50, and at 100 you are in the next place. If you start at night, it is the other way about. It keeps getting faster all the way.

## How it is built

An ordinary 64K cartridge with a Superchip, which is 128 bytes of extra memory. There is no helper processor in it. It needs [dasm](https://dasm-assembler.github.io/) and Python 3 to build, and Node for the tests.

    make
    npm install
    make -j8 test

- `src/game.inc` runs the game. `src/top.inc` draws the score and the sky, and `src/track.inc` draws the track. The track is built three times for each place, one for each track a train can be on. `src/sky.asm` colours the ground, and `src/sounds.asm` makes the sounds.
- `tools/tables.py` works out where everything goes, and holds the pictures and the colours. Change them there.
- `tests/play.mjs` plays the cartridge and checks it.
- `look/` has the sheets of things to dodge that the places were chosen from.

## Inspired by

*Subway Surfers*, *Enduro*, *Sonic the Hedgehog* and *Super Mario Bros.*, and the people who made runners for this console before. [`ACKNOWLEDGEMENTS.md`](ACKNOWLEDGEMENTS.md) says what came from each.

## Who made this, and how

Points & Crossings is made with the help of generative AI models, under the direction of Michael Borck. [`AI-USE.md`](AI-USE.md) says which parts, and how the work is checked.

## Licence

The code and the cartridge are MIT: see [`LICENSE`](LICENSE). The writing and pictures are CC BY-NC-SA 4.0: see [`LICENSE-DOCS`](LICENSE-DOCS).
