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

**Came back.** The name above, for Michael to keep or change. Yes to the ideas: colours are nearly free on this machine, so day, night and seasons cost little. Fog is cheap and changes how the game plays. Rain is the hard one, because the rails use up the objects that would draw it. Of the kinds of track, the model liked the mixture best, because each track would then play differently. They are in section 7 of the spec, with costs. The test cartridge stays on its one question.
