# Points & Crossings

A running game for the Atari 2600. Three railway tracks run into the screen and bend left and right. You run along them, change tracks, pick up coins, jump the barriers and keep out of the way of the trains.

*Points* are what a railway calls its switches, and *crossings* are where one track goes over another. They are also what you score and what you do.

![A coach coming down the left track in the age of horses](shots/coach.png)
![A train coming down the left track, the runner on the right](shots/train.png)
![Jumping a barrier](shots/jump.png)
![Night coming down the track from the horizon](shots/nightfall.png)

**Status, 2026-12-30:** the third test cartridge can be played, with two eras: horses and coaches, then today. It asks one question: does running into the screen feel fast and smooth on this machine? The plan is in [`SPEC.md`](SPEC.md), and the [journal](JOURNAL.md) tells how it goes.

## Playing it

The cartridge is [`cart/points-and-crossings-test-3.bin`](cart/points-and-crossings-test-3.bin). Open it in [Stella](https://stella-emu.github.io/), or build it and play it with `make run`.

| | |
|---|---|
| Fire (space) | Starts, and starts again after a crash |
| Left, right | One track over |
| Up, or fire | Jumps |
| RESET (F2, or Fn+F2 on a Mac laptop) | Starts again at any time |

Pick up the coins. Jump the fences and barriers, or go round them. Go round the coaches and trains: they cannot be jumped, and they come faster than anything else. The numbers at the top are coins, then distance.

**Red rails.** A rail that flashes red has a coach or a train coming on it. Get off it.

**Decoys.** A coin can throw a false glint on another rail, level with itself. The glint is worth nothing. Look for the coin.

**The eras.** You start in the age of horses and coaches. Night falls at 100. At 200 it is morning, and today: trains, and a town. At 300 night falls again, and at 400 you are back with the horses. It keeps getting faster all the way.

## How it is built

An ordinary 32K cartridge with a Superchip, which is 128 bytes of extra memory. There is no helper processor in it. It needs [dasm](https://dasm-assembler.github.io/) and Python 3 to build, and Node for the tests.

    make
    npm install
    make -j8 test

- `src/game.inc` runs the game and `src/picture.inc` draws it. The drawing is built three times for each era, one for each track a train can be on. `src/ground.asm` colours the ground.
- `tools/tables.py` works out where everything goes, and holds the pictures and the colours. Change them there.
- `tests/play.mjs` plays the cartridge and checks it.

## Who made this, and how

Points & Crossings is made with the help of generative AI models, under the direction of Michael Borck. [`AI-USE.md`](AI-USE.md) says which parts, and how the work is checked.

## Licence

The code and the cartridge are MIT: see [`LICENSE`](LICENSE). The writing and pictures are CC BY-NC-SA 4.0: see [`LICENSE-DOCS`](LICENSE-DOCS).
