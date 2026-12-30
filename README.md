# Points & Crossings

A running game for the Atari 2600. Three railway tracks run into the screen and bend left and right. You run along them, change tracks, pick up coins, jump the barriers and keep out of the way of the trains.

*Points* are what a railway calls its switches, and *crossings* are where one track goes over another. They are also what you score and what you do.

![A train coming down the left track, the runner on the right](shots/train.png)
![Jumping a barrier](shots/jump.png)
![Night coming down the track from the horizon](shots/nightfall.png)

**Status, 2026-12-30:** the second test cartridge can be played. It asks one question: does running into the screen feel fast and smooth on this machine? The plan is in [`SPEC.md`](SPEC.md), and the [journal](JOURNAL.md) tells how it goes.

## Playing it

The cartridge is [`cart/points-and-crossings-test-2.bin`](cart/points-and-crossings-test-2.bin). Open it in [Stella](https://stella-emu.github.io/), or build it and play it with `make run`.

| | |
|---|---|
| Fire (space) | Starts, and starts again after a crash |
| Left, right | One track over |
| Up, or fire | Jumps |
| RESET (F2, or Fn+F2 on a Mac laptop) | Starts again at any time |

Pick up the coins. Jump the barriers or go round them. Go round the trains: they cannot be jumped, and they come faster than anything else. A rail that flashes red has a train coming on it. Night falls after a hundred, and it keeps getting faster. The numbers at the top are coins, then distance.

## How it is built

An ordinary 16K cartridge with a Superchip, which is 128 bytes of extra memory. There is no helper processor in it. It needs [dasm](https://dasm-assembler.github.io/) and Python 3 to build, and Node for the tests.

    make
    npm install
    make -j8 test

- `src/game.inc` runs the game and `src/picture.inc` draws it. The drawing is built three times, one for each track a train can be on.
- `tools/tables.py` works out where everything goes, and holds the pictures and the colours. Change them there.
- `tests/play.mjs` plays the cartridge and checks it.

## Who made this, and how

Points & Crossings is made with the help of generative AI models, under the direction of Michael Borck. [`AI-USE.md`](AI-USE.md) says which parts, and how the work is checked.

## Licence

The code and the cartridge are MIT: see [`LICENSE`](LICENSE). The writing and pictures are CC BY-NC-SA 4.0: see [`LICENSE-DOCS`](LICENSE-DOCS).
