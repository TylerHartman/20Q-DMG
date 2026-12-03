# 20Q for Game Boy — Version 3 (experimental full-weight engine)

Separate DMG release based on the V2 title-update source. Build using GBDK 4.4.0 and Python 3:

    GBDK_HOME=/path/to/gbdk sh full/build.sh

The output is `20Q_v3.gb`, a 2 MiB MBC5 cartridge with 32 KiB external RAM and battery-backed stats. No GBC mode is enabled. V2 is not modified.

## Raw matrix

The 3,083 targets and 365 ordinary questions have 1,125,295 raw four-bit connections. The source encodes direction in bit 3, strength code in bits 0–2. Seven codes actually occur: 0, 1, 2, 4, 9, 10, 12. V2 maps these into four effective states; V3 stores every original nibble in both matrix orientations. Opening lists are recomputed from the full weights. The three category questions retain V2's category-mask logic and fixed category bonus/penalty; their original raw data remains in the supplied web source.

## Experimental interpretation

This interpretation is a hypothesis, not a recovered official 20Q algorithm. Raw strengths 0, 1, 2, 4 receive scoring multipliers 0, 0.5, 1, 2 relative to V2's base response table; split multipliers are 0, 0.5, 1, 3. All scoring is integer fixed point in half-point units, including category scoring and shortlist cutoffs. Later question splits round half of an odd candidate weight toward zero; opening split values use doubled multipliers to retain exact half steps. A saturated split score prevents signed overflow in extreme negative-score fallback rounds. The map still uses four monochrome shades; the target detail screen exposes the raw direction and strength. Strength 0 is treated as neutral in scoring and splitting; self-play answers Unknown at strength 0, Maybe/Irrelevant at strength 1, Probably/Doubtful at strength 2, and Yes/No at strength 4.

## Layout and compatibility

Target-major rows: banks 1–39, 80 rows per bank, 183 bytes per row. Question-major rows: banks 64–100, 10 rows per bank, 1542 bytes per row. Existing text, map, catalog and bank 62 code retain their positions. The rank histogram now uses RAM bank 2 after the previous-ranking array, and bonus counters in RAM bank 0 are 16-bit. Bank 0 retains lifetime-stat addresses. V3 answer sequences can be imported, but V2/web replays may select different questions and are no longer exactly reproducible. Controls and modes are retained.

## Tests

Run `sh tests/run.sh` after building to validate the ROM against its raw source and exercise the same C engine with host-side memory and UI shims. Tests are not an emulator or a physical hardware check. Synthetic self-play is not a human accuracy benchmark.

## Guess exclusion update
Both Wrong and Close now reject the guessed object for the active round. Undo clears the corresponding rejection; redo reapplies it. A new round resets all rejections. All training data, score arithmetic and question-selection rules otherwise remain unchanged.
