# How AI was used

Points & Crossings is made with the help of generative AI models. This page says what they did, what I did, and how the work is checked. It covers the work up to 2026-12-31: a plan, fourteen test cartridges, a web page, a manual, a guide, a box and two posters.

## What generative AI models did

- **The search.** Looked for games like this one on the 2600.
- **The plan.** Suggested the name and how the picture could be drawn, and wrote [`SPEC.md`](SPEC.md).
- **The cartridge.** Wrote the 6502 assembly code and the Python program that makes its tables, drew the runner, the coins, the ramps and everything there is to dodge as dots, and chose the colours and sounds.
- **The report.** Wrote the page the cartridge shows after a run, the code it makes, and [the report page](https://reports.retroverse.studio/points-and-crossings/) that the code opens. The runs shown there as examples were played by a program.
- **The tests.** Wrote the program that plays the cartridge and checks it.
- **The words.** Wrote the manual, the guide, the README, the journal and this page. The numbers in the guide were measured on the cartridge by a program, which a model also wrote.
- **The paintings.** Painted the two pictures on the box, the label and the web page. [`art/README.md`](art/README.md) has the words they were painted from. The things to dodge on the box and the posters are the cartridge's own dots.
- **The trailer.** Wrote its words, painted its pictures, composed its music and spoke its lines, and wrote the program that plays the cartridge for it. The game in it is the cartridge itself, recorded.
- **The web page.** Wrote it, and the programs that lay out the box, the labels and the posters.

## What I did

I had the idea: a fast running and collecting game, first from the side, then into the screen along three tracks. I asked whether it had been done and whether it could work on this console. I asked for the track to curve the way Enduro's road does, and which way of drawing would suit it best. I agreed to the plan for a test cartridge, and asked for the project to be public with a journal from its first day. I played the first test cartridge, said it felt good and the speed was about right, and asked about the stray colours on the rails and the trains that were hard to dodge. The second one comes from that. I thought of the eras, and asked for horses and coaches first. When some stray colours were left on the rails, I said to keep them and make them part of the game: they are the decoys. After playing the coaches I said they were not different enough, asked whether we were being too realistic, and suggested side views, animals, space, water, mountains and a menu. From a sheet of twenty things to dodge I put a person in place of the coach and an octopus on the water, and asked for ramps in every place with coins in the air. I played the ramps and said they feel good, and that the sheet looks good. The water, where you are on skis as I had suggested, comes from that. I asked how a player knows the run has ended, and suggested stars at the bottom of the screen for each 100 coins. The ramp that is better jumped, with its coins on the track, is my idea too. So are the coins that change track and the ones that need a jump each, and the page of acknowledgements. The lightning bolt, with more speed and more coins so that the reward has a risk, is mine as well. I asked for the title page, the way to play by QR code, and the settings for sound and for people who are colour blind. I asked how the speed should grow from place to place and from lap to lap, and for a hint on the start screen that the stick chooses the place. I kept the name. I turned down the first title page, because its rails crossed and the ones in the game never do, and suggested joining it to the start screen, with the game playing behind it. I asked for the mountain as a fifth place, and for a report at the end of a run. I asked for the web page, the manual, the box and label, a poster of the places, a second one of the things in each, a guide with hints, and a trailer.

I have followed the Atari 2600 scene for years and I am not an expert on this machine. The experts are the people named below, and many others like them.

## The song

*Which Track?*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the cartridge's manual, guide and README, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## What AI did not make

[`ACKNOWLEDGEMENTS.md`](ACKNOWLEDGEMENTS.md) has the full list. In short: the idea of bending a road by nudging its edges a little on each line comes from Larry Miller's *Enduro* (Activision, 1983). It was studied in Omegamatrix's disassembly, and no code is copied from it. Running along three railway tracks, changing tracks and jumping is the idea of *Subway Surfers* by Kiloo and SYBO. This game uses none of its names, characters or art. [dasm](https://dasm-assembler.github.io/) assembles the code, and Christian Speckner's [6502.ts](https://github.com/6502ts/6502.ts) runs it for the tests and on the web page. The lettering on the box, the posters and the page is Barlow Condensed, by Jeremy Tribby.

## How the work is checked

- I will play it in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, early in the build and again when it is finished. I plan to try it on an UnoCart and a Wi-Fi cartridge too.
- I tried HOW TO PLAY in test cartridge 12, and its QR code opened the manual. I tried the report in test cartridge 14, and its code opened my run on my phone.
- I check the work by playing it. I do not review the code line by line; the automated checks do that job.
- A program plays the cartridge in an emulator, from the joystick. It collects a coin, jumps a barrier, dodges a train and crashes on purpose. It collects every pattern of coins at the slowest and the fastest speed. It takes the lightning bolt, and dodges trains with it. It takes a ramp and collects the coins in the air. It compares the rails with the plan in all 21 bends, and every picture in every place, dot by dot, on each track and at six distances. It earns stars and spends them, and reads the strip at the bottom of the screen. It uses the title page and its menu, and the console's switches. It runs through eleven places in a row and checks the speed and the laps. It measures how bright things are against the ground. It measures the time left over on every frame. It watches the title page play itself. It compares the page of rules with its picture, dot by dot, and has a QR code reader read the code from the screen. It runs from each place into the next, and checks each place's skyline and sound. It looks for stray colours beside a train. It plays at full speed with reactions of 0.4 seconds, to see that every train can be dodged. Then it plays ten long games, in all five places, six looking ahead and four pressing buttons at random, and checks that all of their frames have 262 lines.
- It checks the report. It counts coins, ramps, bolts, jumps and crashes as they happen, and compares them with what the cartridge counted. It compares 32 reports with what they should show, dot by dot, and a QR code reader reads the code of each one off a picture of the screen.
- Another program opens the web page in a browser, at the size of a desk and of a phone, looks for missing pictures and sideways scrolling, and starts, steers and stops the game on it.

Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/points-and-crossings/issues) or send a pull request.

## The project history

Commits that a model helped with carry a `Co-Authored-By` line. So far that is all of them.
