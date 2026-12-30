# The art

`box.png` is the painting on the box and the cartridge label, and `wide.png` is the one at the top of the web page. An image model, `flux-2-klein-4b`, painted both through [`limn`](https://github.com/michael-borck/limn) on Michael's own machine.

Twelve pictures by another model, `juggernautXL_v9`, came first. They had fine sunsets and good runners, but not one of them had a train in it, and hardly any had coins. The game is about both.

| File | Size | Seed | Picked from |
| --- | --- | --- | --- |
| `box.png` | 896 by 1152 | 1 | 4 |
| `wide.png` | 1344 by 768 | 1 | 3 |

**Words, for both:** An adult runner seen from behind, wearing a red headband, bright blue T-shirt, grey trousers and white shoes, sprints away from us between the rails of the middle one of three parallel railway tracks. The three tracks run straight to one vanishing point on the horizon. Five large shining gold coins float in the air in a line above the middle track ahead. On the left track a red and yellow train with two bright headlamps rushes towards us. Dark blue city skyline under an orange sunset sky. 1980s video game box art painting, gouache on board, visible brush strokes, dramatic light, rich colour, no text, no lettering.

The clothes are the ones the runner wears in the city, and the train is the city's.

## For the trailer

The same model painted these two, at 1344 by 768, each picked from two. Their words end the same way.

- `safari.png`, seed 2: Three parallel railway tracks run straight towards us across a golden African savanna at sunset. A huge grey elephant with raised trunk and wide ears charges straight at us along the middle track, kicking up dust. An adult runner seen from behind, wearing a white sun hat, green shirt and dark green shorts, leaps sideways off the middle track. Flat topped acacia trees, orange sky. Wide view, low camera. (It painted one track, not three. The elephant fills it.)
- `space.png`, seed 1: Three parallel railway tracks run straight to a vanishing point across the purple surface of an alien planet, under a black starry sky with one huge ringed planet. An astronaut in a white space suit, seen from behind, runs away from us along the middle track. A silver flying saucer with a blue glass dome and yellow lights races towards us just above the left track. Wide view, low camera.

## The rest is the cartridge's own

- The name, and the things to dodge on the box, are drawn dot by dot from [`tools/tables.py`](../tools/tables.py), the tables the cartridge is built from.
- The pictures of the screen are taken from the running cartridge by [`tools/shots.mjs`](../tools/shots.mjs).
- [`tools/posters.py`](../tools/posters.py) makes the two posters, and [`tools/compose_print.py`](../tools/compose_print.py) the box and the labels.

All the lettering is [Barlow Condensed](https://fonts.google.com/specimen/Barlow+Condensed) by Jeremy Tribby, under the licence in `tools/fonts/OFL.txt`.
