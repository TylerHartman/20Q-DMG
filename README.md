# 20Q for Game Boy

V6.0.2 is my first public release. I wanted to play 20Q on the original Game Boy and be able to see what it was thinking. The cartridge knows 3,083 objects and has 365 questions to work with. Think of something, keep it to yourself, and see how long it takes to guess. If it comes up with something ridiculous, hit **Select**. You can see exactly where your object sits and which answer knocked it down the list.

## Start playing

Open `20Q-V6.0.2.gb` in a Game Boy emulator or load it onto a compatible flash cartridge. The same 8 MiB ROM runs on Game Boy and Game Boy Color. It uses MBC5 with battery-backed RAM for the lifetime win totals. On a Game Boy Color, it automatically uses the double-speed CPU.

| Title screen | Action |
| --- | --- |
| A | Play a round |
| B | Read the credits |
| Select | Switch between Random and Deterministic. The title shows the active mode. |
| Start | Watch a self-play round |
| Left or Right | Toggle the music. The sound effects still play with the music off. |

## A round of 20Q

The first question is “Is it an…” Pick **Animal**, **Vegetable**, **Mineral**, **Other**, or **Unknown**. If your object could fit two categories, pick whichever feels right. That first answer gives some objects a head start. An object can still work its way up the rankings as you answer more questions.

Use the **D-pad** to highlight an answer and **A** to enter it. Along with **Yes** and **No**, you get **Unknown**, **Probably**, **Doubtful**, **Sometimes**, **Rarely**, **Usually**, **Depends**, **Irrelevant**, **Partly**, and **Maybe**. They carry different weights. For example, Yes gives an object a bonus if it fits and a penalty if it doesn’t. Probably does both more gently. Unknown leaves the scores alone. The game moves on to a fresh question, and you still have the same number of counted questions left.

**B** undoes an answer. **Select** opens the Brain. **Start** pauses the round, then **A** resumes or **B** takes you to the title. The line scrolling above the question draws from 1,000 quips. Each answer advances the quip, including Unknown. There’s a different pool for questions 1–5, 6–10, 11–15, 16–20, and overtime.

When 20Q guesses, choose **Right**, **Wrong**, or **Close**. Right ends the round. Wrong and Close both remove that object from future guesses. If play continues, it asks another question before it guesses again.

**20Q gets the win if it guesses correctly within 20 counted questions.** A known starting category counts as question one. If it finally guesses your object on question 21, you still get the win. Overtime runs up to 30 counted questions, with a separate cap of 40 prompts for rounds with lots of Unknown answers. At the result, press **Select** to inspect the round, **A** to play again, or **B** for the title.

## How it decides what to ask

For each object and question, the game can look up whether the object leans toward yes or no and how strong that association is. After each answer it updates the scores. A strong association has twice the effect of a weak one. The previous leader can also get a small temporary ranking bonus if it had positive evidence behind it.

Say you’re thinking of a cow and several animals are near the top. A question they all answer the same way does little to sort them out. A question that puts some on the yes side and others on the no side gives the game a reason to change its guess. It weighs those splits across up to 20 leading candidates and keeps a shortlist of six questions. You might still see hundreds of objects listed as “in play.” That number includes every unrejected object with nonnegative evidence.

The game can guess early when only one candidate qualifies for that leading group. With six or more counted questions, it can also guess if the leader is at least 27 points ahead of the runner-up. Otherwise it keeps asking and makes a guess at 20.

**Random** is the default. Small adjustments to the object and question scores can send two rounds down different paths. **Deterministic** turns those adjustments off. I use it when I want to play the same category and answers twice, then change one answer and see where the games diverge.

### What’s actually in the matrix?

Think of a spreadsheet with one object per row and one question per column. Find the row for **a cow**, follow it over to **Does it have four legs?**, and you have one association. The 3,083 objects and 365 ordinary questions give me **1,125,295 associations**. Behind the opening category prompt are four more columns per object, one each for Animal, Vegetable, Mineral, and Other. Those four category flags fit in one extra byte per object. Unknown skips that category scoring.

The source database packs two associations into each byte. Each four-bit value has a direction in the high bit and a strength field in the other three. When I build the ROM, the packer keeps the direction and checks whether the strength field is at least three. That gives the Game Boy four possible states. Here’s the actual encoding in the cartridge.

| Two bits | Meaning | Example from the database |
| --- | --- | --- |
| `00` | Weak no | A tractor, “Does it usually live on a farm?” |
| `01` | Weak yes | A bull, “Is it smooth?” |
| `10` | Strong no | A chicken, “Does it have four legs?” |
| `11` | Strong yes | A cow, “Does it have four legs?” |

The tractor entry is one reason I like being able to inspect the data. For “Would you find it on a farm?” the same tractor has a **strong yes**. Finding a tractor on a farm and saying it *lives* there are two different judgments, and the game preserves that distinction. Each cell represents the expectation recorded for that particular wording. Those expectations stay in ROM. Playing a round changes the scores in memory, so the next player starts with the same database.

### How does a million-entry matrix fit on a Game Boy?

At one byte per entry, the ordinary question matrix would take about 1.1 MB. I pack four entries per byte and keep the whole database in the 8 MiB cartridge ROM. I actually keep **two copies** there. One puts all the answers to a single question together. The other puts everything the game knows about a single object together. Here’s where the space goes.

| Where it lives | What I keep there | How much space it takes |
| --- | --- | --- |
| Cartridge ROM | The two packed views of the ordinary question matrix | 565,051 bytes of row data combined, about 552 KiB |
| Internal work RAM | One signed 16-bit base score for each of the 3,083 objects | 6,166 bytes, about three quarters of the original Game Boy’s work RAM |
| Cartridge RAM | Bonus totals, the ranking order, previous ranks, rejected guesses, and temporary question totals | Spread across four 8 KiB banks. The lifetime win counters also live here. |

Say you press **Yes** on “Does it have four legs?” The game switches to the ROM bank containing that question. Its 3,083 associations fit in a 771-byte row. The CPU reads a byte, unpacks up to four objects’ expectations, and applies the corresponding points directly to their running scores. Then it reads the next byte. By the end of the row it has scored every object. The only part of the row the CPU needs at any one time is the byte it’s unpacking.

Choosing the next question flips the direction of the lookup. Now the game takes up to 20 leading objects and reads each one’s 92-byte row from the other copy. As it goes, it adds weight to a Yes total or a No total for each question. Those two sets of 365 totals take **1,460 bytes** in cartridge RAM. Self-play uses that same object row to look up how its target would answer.

### How twelve answers fit four stored expectations

The matrix describes the **object**. The answer buttons describe **what you said about it**. The engine combines those two pieces at runtime. Here’s the actual change to an object’s base score from a single answer. A plus moves it up in points, a minus moves it down, and zero leaves its base score alone.

| Your answer | Object expects strong yes | Weak yes | Weak no | Strong no |
| --- | ---: | ---: | ---: | ---: |
| Yes | +8 | +4 | −4 | −8 |
| No | −8 | −4 | +4 | +8 |
| Unknown | 0 | 0 | 0 | 0 |
| Probably | +6 | +3 | −1 | −2 |
| Doubtful | −2 | −1 | +3 | +6 |
| Sometimes | +4 | +2 | 0 | 0 |
| Rarely | −4 | −2 | +4 | +8 |
| Usually | +8 | +4 | −2 | −4 |
| Depends | 0 | 0 | +2 | +4 |
| Irrelevant | 0 | 0 | +1 | +2 |
| Partly | +4 | +2 | 0 | 0 |
| Maybe | +2 | +1 | 0 | 0 |

Try the four-legs question with the cow and the chicken. If you answer **Yes**, the cow gains eight and the chicken loses eight. That single answer opens a **16-point gap** between them if they started even. Answer **Probably** and the gap opens by eight points instead. Answer **Sometimes** and the cow gains four while the chicken keeps its score. That last case is exactly why the extra answer buttons matter. You can give the game a clue without penalizing every object that leans the other way.

The category prompt has its own rule. Selecting Animal asks for a yes match in the Animal column and a no match in each of the other three. A matching weak flag adds three points and a conflicting weak flag costs one. Strong flags double those amounts. All four contribute, which lets two objects start with different scores even if both fit Animal.

### Why did my object drop out and come back?

Open a tracked object after a few answers and you can see two scores. **Score** is the running total of bonuses minus penalties. **Rank score** is the number the game uses to put the objects in order. If the previous leader had positive evidence, it gets a temporary bonus equal to the counted questions plus one, capped at ten. That bonus gets recalculated each turn. It never gets written into the object’s base score.

In Random mode, the engine also adds zero to seven points according to the object’s ID, the position in the round, and a starting value picked for that round. A similar adjustment goes into question selection. That’s enough to swap two close contenders. An object whose evidence is below zero stays below zero after the random adjustment. Tied objects are ranked by their database IDs. The game can do this cheaply by counting how many objects have each integer score and filling the ranking in score order.

The Brain’s **in play** count includes every unrejected object whose evidence is zero or better. An object below zero still receives points when you answer. A few good matches can bring it back. **Wrong** and **Close** are different: you’ve explicitly told the game that guess wasn’t your object, so it stays out unless you rewind past that guess.

### Which objects get to pick the next question?

Say the leading rank score is **90**. The engine takes one third of that score, rounded toward zero, and subtracts it from each candidate’s rank score to get its voting weight. The leader gets a weight of 60. On an ordinary turn the cutoff is 32 below the leader’s weight, with a floor of zero. In this example, a candidate at 59 gets a weight of 29 and qualifies. A candidate at 58 gets a weight of 28 and misses the cutoff by one. The engine takes at most the first 20 qualifiers. At exactly 18 counted questions it widens the window from 32 to 48, giving more trailing candidates a say just before the usual guess at 20.

That explains a slightly odd thing you can see on screen. The Brain can show hundreds of objects in play, yet 20Q can guess early because only one qualifies to vote. The field of possibilities is still large, but your answers have put one object far enough out in front for the engine to take a shot.

### Reading the shortlist

On the Brain’s question shortlist, **Yes** and **No** are weighted totals. A higher-ranked candidate can carry more weight, and a strong association contributes three times its candidate’s weight to that side. The deterministic split score is **twice the smaller total minus the larger total**. Suppose two possible questions both carry 100 points of candidate weight. A 55/45 split scores 35. A 90/10 split scores −70. The first question ranks higher because either answer helps separate the candidates. The ordinary answer-scoring table above doubles strong associations, while this question-selection calculation triples their weight. They’re two different jobs.

The opening shortlist is precomputed for the category and round settings. Once you start answering ordinary questions, the Game Boy works out fresh splits from the current leaders. That’s the part I like watching in Look ahead. Changing one answer can change the leader, which changes the objects used to choose the next question, which can send the rest of the round somewhere else.

If two unasked questions finish with the same split score, the one with the lower question ID comes first. If nobody qualifies to vote, or even the best question scores −1,000 or lower, the engine falls back to six distinct unasked questions. The fallback is seeded from the round state, so rewinding to the same point reproduces the same choices. You can recognize a fallback shortlist in the code because it clears the stored split totals.

### How Look ahead can show you the actual next turn

When I try **Probably** in Look ahead, the game runs the same scoring and question-selection code it would run if I pressed A during play. It temporarily records the answer, updates the objects, ranks them, and shows me the resulting leader and next question or guess. Then it reverses that answer’s points and restores the original question and timeline. Trying **No** starts from the same place. The round’s random starting value stays fixed through all of this, which is why I can compare two answers even in Random mode. Pressing **A** commits the choice I’m looking at.

## Inside the Brain

Press **Select** during a round, pick a tool with **Up/Down**, and open it with **A**. One way I like to use this is to find my object in the catalog and track it before I answer. Then I can check which question finally put it ahead of everything else.

| Tool | How it works |
| --- | --- |
| Live ranking | Scroll through the objects in rank order. The highlighted entry shows how far it moved. Press **A** for its bonuses, penalties, score, and expected answer to the current question. |
| Look ahead | Use **Left/Right** to try different answers. You can preview the opening category, any of the twelve ordinary answers, or feedback on a guess. **A** commits your choice. **B** puts you back where you were, including any redo history. |
| Question shortlist | Use **Left/Right** to inspect the six questions. The Yes and No figures show the weight on either side of each split. Press **A** to see that question on the map. |
| Brain map | See which objects are in play, ruled out, or rejected, and where the leader and tracked object sit. During a question, press **A** to switch to a map of strong and weak yes/no associations. |
| Target catalog | Browse the objects alphabetically. **Up/Down** moves one entry and **Left/Right** jumps 50. Press **Start** to search by the beginning of a name. Pick letters with **Left/Right**, add with **A**, erase with **B**, then press **Start** to browse from a match. |
| Tracked object | Press **A** on an object’s detail screen to track it. This menu takes you straight back to its details, even if it’s nowhere near first place. |
| Round timeline | **Left/Right** rewinds or redoes one event at a time. **A** lets you play from that point and branch by giving a different answer. **B** returns to the end of the recorded timeline. |
| Lifetime record | See how many rounds you’ve won and how many 20Q has won. Replaying part of a finished round counts as practice. |
| Randomize question | At the category prompt, switch to another of the six opening questions. During ordinary play, swap the current question for an unasked one from the full question bank. |

## Self-play

Press **Start** at the title and the game picks a target, supplies its category, and answers questions using that object’s stored associations. Strong associations give Yes or No. Weak ones give Probably or Doubtful. When 20Q guesses, the automatic player checks for an exact match. Press **B** to stop, or **A** after the result to watch another round. Self-play leaves your lifetime record alone.

I use self-play to see how well the game can distinguish objects using its own clues. Playing against a person is a different challenge. You and the database might have very different ideas about whether a cow “usually” does something.

## Music and sound

The full PSP soundtrack runs for about 5 minutes and 5 seconds before it loops. I’m playing it through the Game Boy’s wave channel at a nominal 32,768 samples per second. Each sample is only four bits, so there are 16 possible values. The encoder picks a volume level for each block of 32 samples. That lets a quiet passage use more of those 16 values and then play back at a lower volume.

The music and all four sound effects use this adaptive gain and noise shaping. When an effect plays over the music, the mixer brings the two blocks to a common gain and mixes their samples. That’s how the soundtrack can keep going while you move the cursor, answer a question, or finish a round.

### From the PSP recording to four-bit samples

The music starts as a recording. I convert it to mono, filter it with a 35 Hz high-pass and a 7.4 kHz low-pass, and resample it to 32,768 Hz. Then I apply an 8-to-1 peak compressor with a threshold of −18 dBFS, a soft knee, a 5 ms attack, and a 100 ms release. Once the loud peaks are under control, I bring the overall level back up. That compression changes the loudness range of the performance. The step that saves cartridge space is packing two four-bit samples into each byte.

The full track contains **9,984,156 samples**. I divide them into **312,005 blocks of 32**, padding the last block by four samples. That block size matches the Game Boy wave channel. It has 16 bytes of wave RAM, exactly enough for one block.

### Why quiet passages get their own volume

Imagine a quiet passage that peaks around one-fifth of full volume. Encoded against the loudest possible signal, it only moves across a few of the 16 available sample codes. You can hear the waveform jump between those widely spaced levels. If a block can use a gain of **2 out of 8**, the encoder can make its waveform four times larger before rounding it to four bits. At playback, the driver selects quarter gain. The passage comes back at roughly its intended loudness, but the spacing between its available output levels is about a quarter as large in the encoder’s signal model.

Each block shares one gain setting across all 32 samples. The encoder checks the peak magnitude, leaves headroom where the available gain allows it, and looks across a 17-block neighborhood so a loud transient can bring the gain up in advance. It only lets the gain step down at 16-block boundaries. Otherwise a quiet note next to a loud drum hit could produce several rapid volume changes. This is also why I describe the format as **four-bit PCM with adaptive gain**. There are eight volume settings, but each individual sample still picks one of 16 codes within the setting for its block.

### What noise shaping does here

Suppose the waveform calls for a sample code of 8.3. Writing an 8 leaves a rounding error. My encoder remembers the last two errors and feeds part of each into the next rounding decision. The coefficients are **1.5** for the most recent error and **−0.6** for the one before that. A sample that rounded low can nudge a later sample upward. Over a run of samples, the rounding error has less energy at low frequencies and more at higher frequencies.

I also add a little triangular dither, up to ±0.12 of one sample step, before rounding. It helps break up repeating rounding patterns that can sound like a tone. The feedback error is bounded to ±0.75 of a step. Filtering, compression, gain selection, dither, and noise shaping all happen when the audio is prepared. The Game Boy only has to read the resulting samples and their gain settings.

### What happens every millisecond

At the nominal playback rate, 32 samples last **1/1,024 of a second**, just under a millisecond. The timer schedules **1,024 block updates per second**. The sound hardware plays the samples within each block while the CPU works on the game. The rate describes the block schedule. Reloading and retriggering the wave channel takes time on the physical chip.

1. The interrupt routine sends the prepared block to the wave channel. It briefly disables the wave DAC, sets the left and right output gain, writes the 16 bytes of wave RAM, and retriggers playback.
2. It reads the next block and gain byte from cartridge ROM. A full 16 KiB audio bank carries 960 blocks. The first 15,360 bytes hold samples, followed by the block gain bytes. The music alone spans banks 80 through 405.
3. If an effect is active, it prepares a mixed block. Otherwise it can use the music block directly. At the end of the song the music cursor wraps to the beginning.
4. Before handing control back to the game, the routine restores the ROM bank the game was using. An interrupt can arrive halfway through scoring objects, borrow a music bank, and let scoring resume in the right place.

The timer settings account for Game Boy Color double speed, so the CPU gets more time to think between blocks while the soundtrack keeps its tempo. The encoder also rotates each packed block by one sample to account for where the DMG wave channel starts reading when it retriggers.

### Playing a click over the music

Music and effects have independent gain settings, but the wave channel has to play one combined waveform. Suppose a music block uses gain 6 and the cursor click uses gain 3. The mixer chooses 6 for playback. It brings the click’s sample excursions halfway toward the center value, so the click keeps its relative loudness at the higher gain. Then it averages corresponding music and effect samples, with rounding. Averaging leaves room for two loud samples to coincide.

The effects are short enough that I can keep prescaled copies in ROM. If the effect is quieter, the driver reads the appropriate copy. If the music is quieter, it uses a lookup table to rescale the packed music bytes as it goes. This saves work inside a routine that has to be ready again in less than a millisecond. The movement click, selection sound, win sound, and loss sound all take this path. With the music off, an effect can play by itself, and the audio timer stops once the last block finishes.

## Build from source

Use GBDK 4.4.0 and Python 3. From the extracted project root, run the build with the path to your GBDK installation. The packed audio assets are included.

```sh
GBDK_HOME=/path/to/gbdk sh full/build.sh
```

The output is `20Q-V6.0.2.gb` in the project root. To run the host-side gameplay and audio checks with a host C compiler and GNU-compatible assembler, use these commands from the same directory.

```sh
sh tests/run_v48.sh
python3 tests/test_adaptive_runtime.py
```

## Credits

Robin Burgener created 20Q. Jordan Scales wrote the JavaScript engine I used as the starting point for this port. I’m Tyler Hartman, and I made the Game Boy and Game Boy Color port.
