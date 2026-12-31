# Journal

What was asked, what came back, what was turned down and why, in the order it happened. Newest at the bottom. Where Michael's words are in quotation marks, only spelling and slips are changed. "The model" is the generative AI model in the session.

## 2026-12-30, session 1: can the Atari run?

**Asked.** "I want to make like a Sonic the Hedgehog style game", running and collecting coins. Michael had also seen a web game where you jump on top of three trains moving in or out of the screen, collect coins and switch tracks. "That might be easier to keep smooth than side scrolling (which I think is hard)." Is there a game like this for the Atari already? "Probably not called Sonic (IP issues) but something." If not, is it feasible?

**Came back.** Both kinds exist.

- *Zippy the Porcupine* is Sonic on the 2600 under another name, with 16 levels.
- *Jump VCS* is a rooftop runner seen from the side.
- *RUN51*, from 2026, has three lanes, obstacles and pickups. Nobody in the session has seen its picture, so it is not known whether it runs into the screen. **To look at.**
- Rail Ghost, one of the studio's own Deep Six games, had three lanes stacked one above another. They were dropped because they were hard to read in play.

The forum pages would not open, so this came from search summaries and not from the threads themselves.

The model's advice was to go into the screen. Side scrolling moves the 2600's background in blocks 4 dots wide, which looks jerky. Into the screen, nothing scrolls: bands of colour slide down a track that stays where it is. The hard parts would be things that grow as they come, too many things side by side, and running on the roofs of trains.

**Asked.** Michael remembered the name: Subway Surfers. Could it be "something like Enduro, so it feels like we curve around"? And which is easiest and best: blocks, or a picture 96 by 96 dots, using 60% of the screen?

**Came back.** Neither on its own. Enduro's disassembly showed that the edges of its road are two thin objects, nudged sideways on each line, and that nudging them more bends the road. The 2600 has three such thin objects and the game has three tracks. A 96-dot picture uses up both sprites, flickers, and would have to be stored a frame at a time, so it suits a title page.

**Decided.** A new folder, a public repository, the MIT licence, a README, an AI-use page, this journal, a spec, then a test cartridge.

**The name** is the model's suggestion and is easy to change. *Points* are railway switches and score; *crossings* are tracks over tracks and what the player does all game.

**Asked, while the first files were being written.** What is it going to be called? And should there be "different tracks: train, cars, bike, runners, mixture (one train, one car, one bike) or something? Seasons of the year? Day/night? Different weather conditions, rain, fog, clear?"

**Came back.** The name above, for Michael to keep or change. Yes to the ideas: colours are nearly free on this machine, so day, night and seasons cost little. Fog is cheap and changes how the game plays. Rain is the hard one, because the rails use up the objects that would draw it. Of the kinds of track, the model liked the mixture best, because each track would then play differently. They are in the spec, with costs. The test cartridge stays on its one question.

**Asked.** "Perhaps horses, perhaps different eras (if possible). Not sure, just looking to add some simple variety."

**Came back.** Eras fit well: a stage for each, from horses to steam to today to the future, with the same rules and new pictures, colours and sounds. Added to the spec.

**The test cartridge, the same day.** It plays: three tracks that bend, a town that slides the other way, a runner who jumps, coins, barriers, trains, sounds, and more speed as you go. Night falls after a hundred, and it comes down the track from the horizon. That was not planned. The colours are worked out a few rows at a time, so letting the new ones start at the top cost almost nothing.

**How it got there.**

1. The first picture already had the tracks, the bands, the town and the runner. It was also blue, because the test for day or night was the wrong way round, and the runner stood off to one side.
2. Working out the ground took too long, and frames came out up to 220 lines too long. The far half of the ground hardly moves, so it is now done in two turns.
3. The runner is drawn in a mirror for half their steps. The same switch turned the score round, so the numbers jumped about. It is now set after the score.
4. The left rail shares its colour with the runner, so the colour is changed twice on every line. When those changes were moved a little later, to stop the rail turning red at the runner's cap, one line in the middle of the picture ran over, and only when a coin or a train had just ended. The long games in the test found it.
5. One frame in several thousand was nearly twice as long as it should be. It was the frame on which the town moved, when there was also a lot to do. The town now moves only on the frames with less ground to work out.

**Mistakes in the tests.** The first check of the rails was right that they were one dot out. The first check of the coins was wrong: it looked one line above them.

**Not yet known.** Whether it feels fast, whether there is time to see what is coming, and whether the right rail's stray colours matter. Those are for Michael to say.

## 2026-12-30, session 1 continued: the first play

**Said.** Michael played the first test. "Feels good." The speed is about right, and just the front of a train is fine. Are the stray colours a timing issue? And the trains are hard to miss sometimes.

**Came back.** The stray colours are partly timing, but mostly a rule of the console: a missile has the colour of its player, so the rail drawn by missile 1 took the colours of the train beside it. There is no time on the line to change it back. The way round it is to have missile 1 draw the rail that the train is on, where it does not show. That takes three versions of the drawing code, so the cartridge grew from 8K to 16K.

Then the fault turned out to be useful. The part of that rail in front of the train can be any colour, so it flashes red before the train can be seen. That is the answer to the second question too. Trains are also a little slower, and hit you only when they are right on top of you.

**Checked.** A program played at full speed with reactions of 0.4 seconds, seeing only the flashing rail. It met 76 trains and dodged them all. It did hit 8 barriers, which come with no warning.

**Mistakes, found by the tests.**

- The extra work made some frames too long again. The score is now worked out in halves, on alternate frames.
- When a coin was picked up, a new thing could take its place in the list, out of order. It made one long frame in 40,000, and that is how it was found.

## 2026-12-30, session 1 continued: horses and coaches

**Said.** "Trains are fair now, try the horses and coaches era."

**While it was being built,** Michael was not sure the extra drawing routines were worth it, as he could still see stray colours, except beside the train. "Perhaps we leave the stray colours, and in the manual call them shadow decoys or something, so pretend part of the game?"

**Decided.** The stray colours stay, and they are decoys: a coin throws a false glint on another rail. The three drawing routines stay too, for another reason. They are what lets a train's own rail flash red, and that is what made the trains fair.

**Came back.** A run now starts in the country, with a church and trees on the skyline, coaches, wooden fences, hooves, and a runner in a flat cap. Night falls at 100. At 200 it is today, and at 400 the horses are back. Each era has banks of its own, so the cartridge is 32K.

**The coach took three tries.** Two horses side by side looked like a hut on stilts. One grey horse with the coach behind it looked like somebody in a sombrero. A chestnut horse between two wheels reads as a coach.

## 2026-12-30, session 1 continued: thinking out loud after test 3

**Said.** The horses and coaches are different, but perhaps not different enough. "This is hard because we are front on. Are we trying to be too realistic?" Would a side view make the shapes easier to tell apart? Michael is not sure he reached nightfall, and it is hard to see and test all this.

**His ideas, not decisions:** space, with flying saucers to dodge. Mountains on the skyline. Water skiing among boats. A bicycle. Animals: elephant, lion, zebra. Planes, with the player on a parachute. A menu to choose a vehicles version, an animals version and so on. A story to tie it together.

**The model's view.** Yes to bold shapes over real ones, and to a side view for anything that would be standing on the track or crossing it. Places instead of versions, each with its own traffic, and a menu to start in any of them, which also solves the testing. The parachute is a different game. For a story: you have missed your train, and the line runs through every place and time. At the end of a place there could be a set of points, and the track you are on decides where you go next.

**Drawn.** Michael said yes to a sheet of things to dodge, before any more code: [`look/sheet-1.png`](look/sheet-1.png). It has twenty of them in five places, each 8 dots wide with one colour on a row, shown far, nearer and close. None of them is in the game yet.

**The model's view of the sheet.** Clearest: elephant, zebra, bicycle, flying saucer, alien, sailing boat, snowman and pine tree. Weakest: the coach from the side, still a red block; the lion, which could be a dog; the giraffe, whose neck is lost in the distance; and the ramp, which looks like steps.

**Said, about the sheet.** Put a person in place of the horses and coaches. The ramp looks like stairs and that is fine. "Perhaps add a ramp to all levels and get coins in the air above the track (or is that too hard to show)." And an octopus on the water, now that every place has a ramp.

**Came back.** A second sheet, [`look/sheet-2.png`](look/sheet-2.png), and test 4: the city, a safari and space, each by day and by night. The start screen is the place itself, and the stick changes it, so nobody has to run to nightfall to see it. Every place has ramps that throw you up to coins in the air.

**Showing height.** A coin drawn higher up the screen only looks further away. A black shadow on the track under it fixes that, and coin, gap and shadow are one picture, so it cost nothing in the drawing code.

**The room.** Two kinds of traffic and the ramps needed twice the space for pictures. The sky had been built into every drawing bank, so it moved to a bank of its own, and the cartridge went to 64K.

**Mistakes on the way.** The first person had an umbrella and looked like somebody in a sombrero, as the coach had. Safari coins were the same yellow as the ground. On the start screen the traffic appeared and never moved, which a test caught.

## 2026-12-30, session 1 continued: the water

**Said, about test 4.** "Ramps feel good. Sheet looks good."

**Came back.** Test 5 adds the water, between the safari and space. The runner is on water skis. Speedboats come at you, an octopus sits in the way, and the shark's fin is the low thing to jump. The sailing boats from the sheet went to the horizon, beside an island with a palm tree. The skier's life jacket was orange at first and looked like bare skin, so it is lime green.

**The room.** Four places fill fourteen of the cartridge's sixteen banks. Mountains need tighter packing first.

## 2026-12-30, session 1 continued: stars

**The model asked** what should happen at 100 coins, since the count stopped at 99, and suggested a second chance. Michael said yes, and asked a better question: "How do we know when we have ended the run?" Nothing on the screen said so. The runner fell over and everything stopped. He suggested a star at the bottom of the screen for each 100 coins.

**Came back.** Test 6 has a strip under the track. It shows up to three stars, says GAME OVER when a crash ends the run, and names the place on the start screen. A crash with a star in hand spends it and the run goes on.

**The room.** All 192 lines of the picture were in use, so the strip's 12 came out of the sky.

## 2026-12-30, session 1 continued: two kinds of ramp

**Said.** Do I have to jump at the ramp, or does it throw me up? Should there be coins at normal level sometimes, so the ramp is a decoy? "I was thinking perhaps jump the ramp to get normal level coins?"

**Decided.** Both kinds. A ramp was always worth taking, so there was nothing to decide. Now one in three has its coins on the track, and taking it carries you over them.

**Came back.** Test 7. Coins on the track used to be collected from any height, so that had to change as well.

## 2026-12-30, session 1 continued: patterns, and where it all comes from

**Said.** Coins in the air that need well-timed jumps, one each. Coins on alternating tracks, "forcing quick left, right on the stick". It is fine to miss some, as you do in Sonic. Are coins too close to somebody else's game? Should they be food, or health? Or a mystery box with a question mark?

**The model's view.** Yes to the patterns. Plain coins are in countless games, but ours had a hole in it close up, which made it Sonic's ring, and a question-mark box is Mario's. No to health: the stars do that job already. A lost suitcase could be the mystery box.

**Decided.** Three new patterns, a solid coin, and a star for 50 coins instead of 100, as more will be missed.

**Came back.** Test 8. The game's bank was full, so the sounds moved to a spare one.

**Said, while it was being built.** "Do we acknowledge the inspiration somewhere?" Only Enduro and Subway Surfers were named, in `AI-USE.md`. There is now a page for it, [`ACKNOWLEDGEMENTS.md`](ACKNOWLEDGEMENTS.md), and a line in the README.

**Open.** Instead of the suitcase, Michael suggests a lightning bolt: bonus coins, more speed, or both, so that the reward has a risk.

## 2026-12-30, session 1 continued: the lightning bolt

**Decided.** The bolt instead of the suitcase, and both halves of Michael's idea: faster, and coins count double, for five seconds. You can see what it is, so taking it is a choice.

**Came back.** Test 9. The bolt is on a track you are not on, with a barrier right behind it.

**The picture took three tries.** The first was a scribble. The second was half white and vanished into the rail. The third is one electric blue, tall and thin.

**Mistakes.** Coins left over after a star were counted wrongly at first: the game counts in decimal, and the sum took away an ordinary number. A test caught it. Another test failed now and then because it changed the speed in a single frame, which never happens in play.

## 2026-12-30, session 1 continued: a title page, laps and contrast

**Said.** Nothing more to add to the play: "I want it so decisions are interesting, do I switch, jump, grab the bolt". It feels different enough. Now it needs a title page, how to play with a QR code to the manual, and options for sound and display, with black and white for colour-blind people. Should the start screen say that the stick chooses the place? Does it get faster with distance, and what happens to a good player who goes round and round?

**The model's view.** The drawing does not have to be simplified; the rules were what had run out of room. Black and white takes clues away, so more contrast helps more. And the speed stopped growing half way round the first lap, so a good player could go on for ever.

**Decided.** Make room, then the title page, the settings, the manual and its page, and last the QR code. Each place starts a little slower than the last one ended, and faster than the last one started, up to a limit.

**Came back.** Test 10.

**Mistakes.** The first contrast setting had grey stripes, and grey legs vanished into them. The stripes are dark blue now. Measuring it also showed that the log on the safari was nearly invisible at night in full colour, and the shark weak on the water, so both have a light edge now. Going from the game to the title page made one frame a line too long. And one frame in 5,000 of the longest game ran out of time and would have made the picture jump: the new rules had used up what was spare. Two empty lines at the top of the screen are now time to think, and a test watches the margin.

**Open.** The name goes on the title page, the web address and the QR code, and Michael has not said yet whether he likes it.

## 2026-12-30, session 1 continued: the title page is the game

**Said.** Keep the name: you cross the tracks and get points. The title page looks good, but the three rails cross and that never happens in the game. Could the title and the start screen be one, "kind of like a demo version", with the place in the menu? Or a page like Title Cart's, with sprites walking across?

**The model's view.** Join them. The name fits where the score and the sky are, so nothing has to be cut off, and the menu is the strip at the bottom, one line at a time.

**Decided.** That, with the runner playing alone.

**Came back.** Test 11.

**Mistakes.** The model had said that a program with ordinary reactions dodged every train at top speed, even with the bolt. That was true of the dice it had rolled. With more dice about one in 45 got through, so the top speed came down from 3.25 to 3, and 3.5 with the bolt. The demo's thinking first used memory that the score needed, and made a frame too long whenever a run started. Things at the very bottom of the track had always left a few dots over the words there; they are gone.

**Said, while it was being built.** Time for a landing page, a manual, box art, a cartridge label, posters of the four places and of the things in them, and a strategy guide; then a card on the 2600 site and a cartridge in Switchbox.

## 2026-12-30, session 1 continued: the page, the manual, the guide and the prints

**Came back.** Everything on that list but the card and Switchbox: a manual, a guide called "Which track?", a box, labels, two A3 posters and a web page that plays test 11.

**The guide is measured.** A program ran the cartridge to find out how long a red rail gives you (2.5 seconds at the start, 1.1 at full speed), when to press for a jump, and what comes along in a lap. Two tips came out of it that nobody had planned: the time for a jump is the same at every speed, so a fast barrier only looks further away, and three stars with 49 coins are nearly four stars.

**The box took two painters.** The first one painted twelve handsome runners at sunset and not one train. The second put in the train, the coins and all three tracks at the first try.

**Mistakes.** The first picture for the back of the box said "Get off the red rail" under a rail that was white: the rail flashes, and the picture was taken at the wrong moment.

**Said, while it was being built.** Can there be a trailer, too, in the Trailerwright style?

**Came back.** A trailer of 52 seconds. A program played the game for it, twelve times over, stepping off each train's track as late as it dared. It never crashed. The run in the film has six lightning bolts, three stars and one elephant.

**Mistakes.** The model said that the web address worked. It had read the answer for a different spelling, without the last s. Michael put the s in, and the page, its card on the 2600 site and its cartridge in Switchbox went live the same evening. Michael said yes to the trailer, and it went on the page too.

## 2026-12-31: HOW TO PLAY

**Said.** Yes, build test 12.

**Came back.** A sixth line in the menu, one push up from PLAY. It opens a page with five small pictures and ten short lines: the stick, the red rail, the ramp, the bolt and the star. Down shows a QR code, and a phone that looks at it opens the manual.

The words only just fit. HOW TO PLAY was three dots too wide for the strip, so its L and Y are narrower than anybody else's.

The code does not hold the manual's own address. It holds a shorter one that leads there. That makes the squares bigger, and if the manual ever moves, the cartridges people already have will still find it.

**Checked.** A program compared every dot of the page and every square of the code with what they should be. A code reader read the address off the picture of the screen.

**Said, after trying it.** "Both work, how to play and QR code to manual."

## 2026-12-31, continued: the mountain

**Said.** "Can we add mountain?" And a report at the end of a run: a simple one in the game, and a QR code to a fuller one on the web, the way the Keepers games have it.

**Came back.** The mountain, as test 13. A skier comes at you, a snowman stands on the track, and there is a log to jump. By day it is rock and snow. By night the northern lights are out and the snow is green with them. White snow was no good, because the rails are nearly white too.

A place used to take three of the cartridge's sixteen parts, and four places had filled it. Now a place takes two. The pictures did not change; they were packed closer together. The report gets the part that is left over.

**Mistakes.** The runner's first coat was orange, and on so small a figure it looked like bare skin. It is red now.

Two lists in the program still had four entries for five places. So space lost its skyline and the skier hummed like a flying saucer. All the tests passed. A look at the new poster showed the empty sky. Now a test checks the skyline and the sound of every place, and the build stops if the list of sounds is too short.

## 2026-12-31, continued: the report

**Came back.** Test 14. After GAME OVER, down opens a page with how far you got, the coins, the stars you spent, the jumps, the ramps, the bolts, and what ended the run. Down again shows a code. A phone opens it as a fuller report: a strip of the places the run went through, in the cartridge's own pictures, with a pin for every crash there was room for.

The code is the same size as the one for the manual, and it holds a lot less than a Keepers report does. So a choice had to be made. It has the coins of the first ten places, the first four crashes and the last one. A longer run than that keeps its totals and loses the rest.

**Mistakes.** The counting made the game slower where it hurts most, when a coin is picked up on the frame that something new appears. There were 40 of the console's cycles left where there had been 136. Now the new thing waits one frame.

The program that colours the ground borrowed four bytes that belong to the score, and the last two figures of the score broke up on every other frame. An older test caught it.

**Said, after scanning the code.** "Yes, report looks good." So test 14 went on the page.

**Asked.** Do the posters, the manual or the guide need the new place? The box, both posters and the manual had it already. The guide did not, and it has it now, with a part on what to look for in a report. The back of the box says that a code shows your whole run on your phone. The trailer stays as it is.

**Decided.** The game is feature complete. Next are feedback from playtesters, and Michael's own tests on his cartridges and consoles.
