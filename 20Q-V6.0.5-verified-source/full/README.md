# 20Q V6.0.5 — Startup splash (GBDK build)

Built from the V6.0.3 Category Lock source with the original GBDK toolchain. The V8 160×144 four-shade splash is encoded as 212 unique 2bpp tiles and a 20×18 tile map. It appears once at startup; press and release Start to enter the existing title menu. Audio starts at the menu, as the splash is shown before the original audio/font initialization. CGB now uses the same neutral grayscale palette on the splash as the rest of the game. No green-tinted splash palette is applied. No changes to inference, saved statistics format, or audio assets. The final ROM is 8 MiB, with data banks 1–61 and audio banks 64–511 byte-identical to V6.0.3. Fixed code ends at 0x3F8F (exclusive). Splash assets and routine are in bank 63.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh` (Python 3 and Pillow required). The build creates `20Q-V6.0.5.gb` at the archive root. `make_splash.py` generates `splash_data.h` and verifies pixel-perfect conversion. The normal bank packer assembles the original data and audio into the freshly linked ROM, and updates checksums. No machine-code patch of the old ROM is used. The finished ROM was tested in PyBoy in DMG and CGB modes, including the splash, credits, title, and a complete self-play round. Physical hardware was not tested. Distribute the packed ROM from the project root. The linker intermediate lacks game data and audio. The build removes it after packing.

## Previous version

# 20Q V6.0.3 — Category Lock (source-only release candidate)

Based on V6.0.2 comma revision. Question 1 has a sixth cursor-selectable row: `Category Lock: OFF/ON`. Up/down selects the row, A toggles it without advancing, and B, Select and Start retain their prior actions. Each new round starts OFF; Unknown bypasses the lock. Self-play uses the original unlocked behavior unless a host test explicitly enables the lock.

Locking uses each object's primary category, determined by the same strongest positive association and tie ordering already used by self-play. The 3,083 objects partition into Animal 571, Vegetable 254, Mineral 194 and Other 2,064. The existing rejection bitmap permanently excludes all other objects after Q1. Normal answer scoring, guessing and question-selection ranking retain their existing logic. Q2 preview/commit uses a precomputed category-restricted shortlist for all nine noise phases. Wrong/Close and undo/redo cannot restore an object excluded by the category. The existing manual Randomize question and no-active-candidate fallback are retained; the object lock remains in force even in those paths. The object catalog remains a full database browser.

## Build status

GBDK 4.4.0 was unavailable in the editing environment, so no V6.0.3 ROM was built, and linker fit, Game Boy hardware behavior and audio timing are not yet verified. The source includes the old linker map and PCM assembly for reference only; the normal build regenerates both. No audio assets or PCM code were modified.

```sh
GBDK_HOME=/path/to/gbdk sh full/build.sh
sh tests/run_v48.sh
python3 tests/test_adaptive_runtime.py
```

Without GBDK, run `sh tests/run_v48.sh --source-only` for native source tests (not Game Boy hardware emulation). The new tests exercise all 45 category/noise combinations, Q2 shortlist parity, the A-toggle menu, the Unknown bypass, exclusions, undo/redo, and all 3,083 deterministic synthetic target rounds. The historical `selfplay.csv` remains the unlocked V6.0.2 baseline.

## Previous release notes

# 20Q V6.0.2 for Game Boy and Game Boy Color

V6 is the quip release built from V5.9.2. V6.0.2 removes the extra marquee pause at the beginning and wrap point: each character advances every 14 VBlanks, including the first and wrap steps. This is constant-rate character scrolling, not pixel-level scrolling. The release ROM was patched directly from V6.0.1 because GBDK was unavailable; the matching C source is included for normal rebuilding. The original linker map is retained for the patched ROM.

The question header scrolls one of 1,000 quips from five pools. The displayed question number chooses the pool (1-5, 6-10, 11-15, 16-20, and 21 onward). Each answer advances the quip, including Unknown. The category prompt and self-play use the same header. Opening a menu and returning restores the quip for that turn. Banks 57 and 58 hold the editable text packed from `full/quips.txt`.

Look Ahead supports all twelve question responses and all three guess responses. After rewinding, you can preview a different answer, commit it with A, or press B to return with the original question and redo history intact.

Cosmetic comma revision: the title now reads `1,000 quips`. The release ROM changes only the title string pointer, adds the longer string in unused bank 62 space, and updates the global checksum; version remains V6.0.2.

## Build and test

From the extracted project root, use GBDK 4.4.0, Python 3, and a host C compiler with GNU-compatible assembler support for the native tests. The archive includes the packed soundtrack and sound effects.

```sh
GBDK_HOME=/path/to/gbdk sh full/build.sh
sh tests/run_v48.sh
python3 tests/test_adaptive_runtime.py
```

The build writes `20Q-V6.0.2.gb` to the project root. The 8 MiB ROM supports DMG and GBC with MBC5 and battery-backed RAM. To compare all 3,083 deterministic self-play outcomes, run the native test suite above, then run:

```sh
tests/comparison 0 0 > current-selfplay.csv
cmp selfplay.csv current-selfplay.csv
```

The host-side marquee test checks 100 consecutive 14-frame steps across multiple wraps. The patched ROM differs from V6.0.1 by eight bytes total (two timing operands, four version digits, two checksum bytes); the database and audio banks are identical. No physical hardware or emulator timing test was performed.

## Release history

The notes below record development of earlier versions. Filenames, test commands and build sizes in those entries belong to their respective releases.

## V4.5 thinking rules

Look Ahead, the opening shortlist and gameplay use the same category table and the same selection for the current round. Deterministic Unknown uses the all-object table. Random openings are precomputed for each category and round phase using the same object and question scoring as later turns. Both modes automatically use the first entry. The Brain menu can explicitly select a different question from the six-entry opening shortlist. Subsequent questions use balanced selection. Random mode also restores the earlier PSP-derived 0–7 object and question score adjustments and round-dependent fallback. The phase is fixed per round for undo/redo. Deterministic mode uses zero adjustments and a reproducible fallback. Self-play still chooses a target separately.

The automatic current-leader ranking bonus, early guesses, Unknown counter, rejected guesses and in-game undo/redo are retained. Web replay and the experimental confirmation selector were removed.

Run sh tests/run_v47.sh and python3 tests/verify_pcm.py after building. The bundled benchmark-summary.csv describes previous releases and does not measure the revised random mode.

## Historical design and benchmarks

## Verified native behavior incorporated

Addresses are virtual addresses in the decrypted European PSP ELF (file offset = address + 0xc0 for this load segment).

- `0x2045a0`: response table; unchanged from V2.1. The entire extracted 568,843-byte data block matches the PSP executable at file offset `0xf73f1`.
- `0x10920`: 4-bit to 2-bit flags (unchanged).
- `0x204710`: category response codes U/A/V/M/O. `0xed78` skips Unknown (numeric zero). `0xed80–0xee18` expands a known category into four Probably/Doubtful evaluations, one per hidden A/V/M/O matrix column, doubling gains or costs for strong associations. The actual fourth column is no longer approximated by absence of the first three. Stored category flags now occupy one byte per object.
- `0xece8–0xed04`: the previous leading object gets an additional bonus capped at 10, based on the question count. V4 implements this as a transient rank contribution, not a persistent change to the base bonus/penalty totals. The leader is recorded with each event for undo/redo.
- `0x155c0`, `0xfdf8–0xfe00`, `0xeee0–0xeeec`, `0xe620–0xe634`: native LCG and 0–7 score noise. V4 uses the exact low-three-bit LCG cycle but chooses a round-local phase and derives it from event position; the native global random stream and UI call schedule are not reproduced. Deterministic mode disables the noise. The normal opening is now ranked from category scores; Unknown retains the legacy full-database opening, and Brain can explicitly shuffle the top six. Random mode perturbs object and question scores on subsequent rounds, not just Q2. Ranking diagnostics distinguish base scores from rank scores.
- `0x2047b8`, `0xed38–0xed74`: native guess-feedback table and exclusion of previously guessed objects during ordinary recomputation. V4 retains V2.1's Wrong/Close exclusion and reversible history; Right ends the round.
- The original PSP can guess before Q20 and has other fallbacks (e.g. `0xf954–0xf990`, `0xe6d0`). V4.1 adds the native early-guess criterion (0xf940–0xf990): one active candidate, or a lead of at least 27 points (default initialized at 0xfe04) once the native next-question counter reaches 7. The native counter starts at 1 before answering the category, so V4.1 checks turn>=6, with at least one ordinary question answered. It retains the port's forced Q20 guess, Q30 limit, one question after rejected guesses, no-positive-candidate fallback, and legacy no-category web replay pathway. Native PRNG ordering, alternative question-selection branches and exact native guess timing are not fully reproduced. History expanded to 56 events; old web replay import remains a legacy no-category mode and cannot reproduce early guesses. Randomized game paths cannot be replayed from answers alone without the random state. The new rank perturbations and category scoring may change question paths; old web import uses the retained no-category deterministic path.

## Memory and testing

16-bit bonus storage avoids overflow after four category evaluations. Histogram expanded to +/-280, disjoint from the rejection bitset in SRAM bank 1; prior ranking stays in bank 2. Fixed bank fits (link map end 0x3F9A); stats screen moved to existing bank 62. Matrix banks, strings and catalog are unchanged from V2.1. SRAM save stats address is unchanged.

    python3 tests/verify_psp.py
    sh tests/run_rejections.sh
    sh tests/run_v4.sh

Optional independent source verification with your own decrypted PSP ELF:

    python3 tests/verify_psp.py /path/to/20q.elf

The native harness checks the C inference code, not an emulated or physical Game Boy. The GBDK compiler issued its existing optimizer warning, with no errors. Deterministic self-play completed all 3,083 targets: 3,049 exact first guesses, including 2,869 correct early guesses, average first guess at Q15.46, earliest Q8, and all 3,083 correct by Q22. This is an artificial consistency test, not proof of human guessing accuracy. See the separately supplied CSV. Hardware performance and behavior remain to be verified.

Early-guess tests: synthetic score-gap boundaries, 3,208 deliberately rejected guesses including 117 early guesses, no repeated guesses, undo/redo, maximum observed history 43 events.

## V4.2 changes

V4.2 is a separate derivative of V4.1; all prior ROMs are unchanged. Reconstructed the leading-object confirmation selector from the European PSP ELF at 0xe6d0–0xe938 and the dispatch at 0xf9a8–0xf9d4. If the leading active object matches the prior event's leader, the engine attempts the confirmation selector. Each other active candidate contributes 1 (weak association) or 2 (strong association); its contribution is positive if its expected answer differs from the leader, and negative otherwise. Double the total if the leader's association is strong, then add the existing 0–7 round-local noise in Random mode. Select the highest-scoring unasked question; ties are resolved by question ID in deterministic mode. If the best score is negative, fall back to the balanced selector. The native eligibility checks beyond asked status, full native candidate-filtering rules and global PRNG stream remain approximations. The port's top-20 active set, early guesses, no-repeat guesses, deterministic mode and category scoring are unchanged. Legacy no-category web replay remains balanced. Brain shortlist Yes/No numbers represent weighted competitor counts in confirmation mode, rather than the ordinary balanced-split sums.

Question accumulation still runs from fixed ROM; shortlist scoring is now banked in bank 62. Scratch leader flags occupy 365 bytes in SRAM bank 3 at A600, disjoint from the two 730-byte sums. Fixed code end 0x3e01. The compiled ROM is 1 MiB. No changes to either training matrix or category associations. Reproducible tests are in tests/test_confirmation.c and tests/run_v4.sh.

V4.2 deterministic self-play: 3,083 games; 2,887 correct first guesses (93.64%); 2,430 early guesses, all correct; mean first guess Q16.12, earliest Q6; all 3,083 eventually correct by Q26. V4.1: 3,049 correct first guesses (98.90%), 2,869 early guesses, mean Q15.46, all eventually correct by Q22. This is a self-consistency test, not a human-play benchmark. Confirmation test independently checked 853 real confirmation decisions and synthetic negative-score fallback, plus undo/redo. Native harness is not an emulator. Existing optimizer warning remains. Physical hardware tests and speed comparisons are outstanding.

## V4.3 changes and limitations

V4.3 is a separate experiment derived from V4.2. `fd1c–fd5c` in the original ELF skips incrementing the native question counter when response numeric code is zero. The port now tracks physical prompts and Unknown answers separately, displays and uses the counted-question total (including a known opening category), and marks every answered question as asked even when the answer is Unknown. Undo/redo reverses both counts. Leader bonus and the Q19 pruning offset use the native next-question counter (counted + 1). A previous leader with no positive evidence is not given a persistence bonus (a conservative adaptation). Normal category play no longer forces twenty candidates into an empty active set; no eligible candidates means no confirmation or score-gap early guess. Balanced selection accepts scores strictly above the native -1000 starting threshold. When selection fails, a reproducibly seeded fallback supplies six distinct unasked questions. The original random fallback at e96c has a 20-attempt loop and native dispatch at f9e0 does not visibly copy its return into $17; this port deliberately implements an effective fallback, not a verified exact reproduction of that dispatch. Random mode still uses the pre-existing round-local low-bit cycle for score noise; the full native global random sequence and native question metadata checks are not reconstructed. The unknown-category opening now uses the normal selector/fallback instead of the old fixed full-database opening. Legacy replay without category retains the old initial list and increments every prompt.

The game still guesses after 20 counted questions and ends after 30 counted questions (or 40 physical prompts, or 55 logged events); after a rejected guess at least one further question is required. These are handheld-specific limits and are NOT the PSP's exact endgame timing. Physical prompts, not the internal evidence counter, are the comparison time axis. This means wins after physical prompt 30 are reported separately. The native C harness tests the same inference source with cartridge/RAM emulation stubs; no hardware/emulator testing was performed. Both matrix copies and all 12,332 category cells were checked against the original data, and response constants were verified against the decrypted PSP ELF. GBDK 4.4.0 compiled successfully with the existing optimizer warning.

Run: `sh tests/run_v43.sh`; `tests/comparison PROFILE MODE` after building, where PROFILE=0..7 and MODE=0 deterministic or 1 seeded random. Profiles 0/1 are ideal and seven-level answers, 2/3 10% incorrect, 4/7 20% incorrect, 5 uncertainty with no deliberate errors, 6 5% incorrect. Compare using physical prompt number; `counted` in the CSV is the final evidence count.

Results: 49,328 V4.3 games; deterministic 9,782/24,664 correct first guesses, 16,948 wins by physical Q30, 17,310 eventual wins; seeded random 10,423/24,664 correct first guesses, 17,325 wins by physical Q30, 17,655 eventual wins. These artificial tests do not establish real-human accuracy. V4.1 remains the stronger measured baseline.



## V4.6 PCM music (experimental hardware build)

Derived from V4.5. Inference code and all data banks 1–61 are unchanged, aside from making foreground ROM bank switches update GBDK's bank shadow for safe interrupt restoration. Title and credits say 4.6. Left or Right on the title screen toggles music (turning it on restarts the track). Music starts automatically and loops. No GBC mode or speed change.

The soundtrack is converted from the supplied PSP ISO's `PSP_GAME/USRDIR/Audio/20QPSPMusic.mp3`: mono, 10,000 Hz, 4-bit PCM, high-pass 35 Hz, low-pass 4.4 kHz, peak headroom. 3,046,923 actual samples plus 21 padding samples occupy 1,523,472 bytes. The 4 MiB MBC5 ROM reserves banks 64–255 (3 MiB) for audio; only banks 64–156 are used. A separate 16-byte block is loaded into CH3 wave RAM by a fixed-bank timer ISR. 625 blocks (20,000 samples) are scheduled over exactly 131,072 ticks of the 65,536 Hz nominal timer clock, alternating 209- and 210-tick intervals. The APU's in-block rate is 2,097,152/202 = 10,381.94 Hz so there is room for the DAC-off wave RAM reload. Thus the data and nominal average block consumption rate are exactly 10 kHz, NOT a hardware-measured uniform 10 kHz DAC stream. DMG wave-channel retriggers, interrupt latency and LCD timing can cause audible artifacts. The blocks are rotated to account for the DMG wave-channel first fetch at index 1. GBDK's OAM DMA is disabled because this game uses no sprites; the timer ISR waits for a VRAM-accessible LCD mode before returning, matching the default ISR safety convention. The raw timer handler saves/restores the interrupted ROM bank; GBDK's normal banked calls update their shadow before the bank-register write. Bank selection remains 8-bit MBC5. The existing compiler optimizer warning remains. No real Game Boy or audio-capable emulator was available, so audible quality, hardware interrupt timing and CPU load remain unverified. Estimated base ISR work is a few percent of CPU time, plus variable LCD/interrupt waiting.

Build using `GBDK_HOME=/path/to/gbdk sh full/build.sh`; the prepacked `full/music.pcm` and `full/pcm_data.h` are included. To regenerate from your original MP3, run `python3 full/convert_audio.py /path/to/20QPSPMusic.mp3` (requires ffmpeg and numpy). Run `sh tests/run_v46.sh` and `python3 tests/verify_pcm.py` after building. The native inference harness stubs out audio and is not an emulator. The PCM test verifies every block in ROM, all bank transitions, loop endpoint, nominal cadence and timer vector; it does not test APU playback. Prior benchmark-summary.csv is historical, not a new audio-on hardware benchmark.


## V4.7 higher-bandwidth PCM music

Derived from V4.6, preserving game logic, game data banks 1–61, music toggle and loop. The original PSP soundtrack MP3 was independently extracted from the supplied ISO and SHA-256 matched the V4.6 source hash. It is resampled directly from the original, not from the previous 10 kHz PCM. Mono, 16,384 Hz, four-bit PCM, high-pass 35 Hz and low-pass 7.4 kHz. Peak normalized to the full quantizer range without overdrive, and NR50 set to maximum (0x77), with CH3 output level 100%. No additional volume reduction or dynamic-range compression. The stored PCM contains 4,992,078 samples plus 18 padding samples, 156,003 blocks and 2,496,048 bytes (2.38 MiB). Audio ends at bank 216, address 0x5630 (exclusive).

The 65,536 Hz timer reloads 128, giving exactly 512 block interrupts per nominal second (8,192 CPU clocks per block). The CH3 in-block frequency is 2,097,152/120 = 17,476.27 samples/sec; a 32-sample wave cycle uses 7,680 CPU clocks, leaving 512 clocks for the gap and refill. The compiler emits an unrolled 16-byte copy (320 clocks for the copy instructions alone). The physical waveform is not a uniformly spaced 16,384 Hz DAC stream. Interrupt latency, wave retrigger transients, LCD timing and analog output distortion remain unmeasured. No actual hardware or audio-capable emulator was available. The nominal timer and packed data have been verified, not playback quality. The existing optimizer warning remains.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Regenerate PCM using `python3 full/convert_audio.py /path/to/20QPSPMusic.mp3`. Verify using `sh tests/run_v47.sh` and `python3 tests/verify_pcm.py`. The entire game data region was verified byte-for-byte against V4.6. Native inference tests passed (opening, Unknown, fallback, rejected guesses, history and early guess thresholds). All audio blocks, bank transitions, loop endpoint and ROM checksums verified. V4.6 is unchanged.

## V4.8 — Original PSP sound effects

Four VAG files were recovered from `PSP_GAME/USRDIR/Audio` in the supplied European PSP ISO. No distinct Yes/No sample files exist in that directory. The port maps the cursor sample to directional input, selection feedback to A/B/Start/Select and self-play choices, and the win/lose samples to the port's 20Q Wins/Player Wins result respectively. This mapping is a port design choice based on asset filenames, not a verified reconstruction of the PSP's event dispatch. Both Yes and No use the selection sample. Win/lose effects have priority over menu feedback; newer equal-priority effects replace the prior effect. Audio remains available when title-screen music is turned off. One block of already-prepared audio can precede an effect.

The four original samples are converted independently to mono 16,384 Hz, 4-bit, peak-normalized PCM, high-pass 35 Hz, low-pass 7.4 kHz. Total unpadded block storage is 69,440 bytes; bank-aligned allocation is 98,304 bytes (banks 217–222). V4.7's exact packed music and game data banks are unchanged. The single wave channel mixes music and one effect in software: when both play, the quantized output is round((music + 2*effect)/3), ensuring no arithmetic overflow or clipping. Music is temporarily ducked while the effect plays and returns to its original level afterward. A one-block pipeline outputs the previous prepared block before preparing the next to reduce timing variation from the mixer. The LR35902 mixer preserves its registers and uses a fixed-ROM lookup table. The original full-volume soundtrack is preserved when effects are not active. The title screen's Left/Right control still toggles music only.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output `20Q-V4.8.gb`. The prepacked music and effect assets are included. To regenerate effects from your original ISO's Audio directory, run `python3 full/convert_sfx.py /path/to/Audio` (requires ffmpeg and numpy).

Verify: `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`. The last script independently executes the actual linked mixer instructions for every possible pair of packed music/effect bytes. Mixer cost is 4,904 CPU clocks per 32-sample mixed block, excluding timer ISR entry/exit, bank selection, copying, and LCD wait. This is a considerable transient CPU load, not a hardware benchmark. Audio playback and interaction under load have not been tested on actual hardware or a full emulator. All 156,003 music blocks, all four effect assets, game matrix data, inference tests and ROM checksums passed. Fixed code ends at 0x3FDD, before the 0x4000 bank boundary; the decimal display helper was relocated to bank 62. The existing optimizer warning remains. V4.7 has not been altered.

## V4.9 — Reduced display and audio workload

Question, guess and opening-category cursor navigation updates only the previous and new cursor characters instead of clearing and repainting the screen on every directional press. Full screen transitions still redraw normally. The mixer now uses a packed, rounded 50/50 average of the two 4-bit streams, rather than the V4.8 1/3 music + 2/3 effect LUT. Music outside effects, all assets, sample rate, playback timer and inference logic are unchanged. The compiled mixer was checked exhaustively for all 65,536 byte pairs: 2,344 clocks/block instead of 4,904 (52.2% reduction for the mixer alone). No clipping in the arithmetic; the half-up rounding can add a fractional-LSB positive bias. The full interrupt overhead and hardware display/audio quality are not measured. All existing headless regression tests and packed PCM/matrix verification pass. Fixed code fits in bank 0; existing optimizer warning remains.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output `20Q-V4.9.gb`. Verify: `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`.

## V4.10 — Incremental menu redraws

The title screen keeps its static text on screen: SELECT changes only the random/deterministic label, and Left/Right changes only the music label. The Brain list and the existing answer/category menus update two cursor characters per directional movement. Live ranking, question shortlist, object catalog, search, timeline and both look-ahead views update their changing text fields without clearing the whole screen; shorter strings overwrite trailing characters. Search only reruns the prefix lookup when the query itself changes. The map no longer recalculates for irrelevant button presses. Actual screen transitions and switching map views still redraw normally. The pause and result screens wait for actionable inputs rather than rebuilding on unrelated inputs.

The text-row helpers reside in ROM bank 62 and use the existing IBM font's tile encoding (first loaded font starts at tile zero). The low-frequency PCM control functions were relocated to bank 63 to fit the fixed ROM; the timer ISR and mixer remain fixed-bank routines with unchanged source logic. All music, effects, game data banks and training weights are byte-identical to V4.9. No sample-rate or volume changes. The native host test simulates 90 screen-content checks, cursor wrap, title toggles, catalog/search/shortlist/ranking/timeline/look-ahead/map navigation and wrapped/shorter strings. All 3,083 deterministic self-play results are byte-identical to V4.9 in the native harness. Original regression and compiled mixer tests pass. Real hardware frame pacing, audio output and CPU usage have not been measured.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output `20Q-V4.10.gb` (4 MiB). Verify: `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`.

## V5.0 — Release designation

Renamed V4.10 to V5.0 at user request. Only the title, credits, cartridge identifier, and build/verification filenames changed. No inference, audio, or menu logic changes.

Build output: `20Q-V5.0.gb`.

## V5.1 — Audio cleanup

Built directly from V5.0. The fixed-bank wave uploader now reads the prepared 16-byte block with sequential `LD A,(HL+)` and writes wave RAM via `LDH`. Pointer setup and the ready check occur before shutting off CH3. Verified linked instruction sequence: 320 clocks for the copy, 340 clocks from the DAC-off write to the DAC-on write, 360 clocks from DAC-off to retrigger. V5.0's linked C copy used 448 clocks for the copy alone; its DAC-off to retrigger path also included the ready check. The CH3 period changes from 120 to 121, giving 7,744 nominal clocks per wave cycle and 448 clocks of refill margin per 8,192-clock timer interval. The nominal block rate remains 512 Hz and the encoded sample rate 16,384 Hz. The actual DAC timing is not uniform and the driver still disables/retriggers CH3; interrupt jitter, model-specific wave behavior and audible artifacts remain possible. No hardware APU measurements have been made.

The soundtrack is regenerated from the original supplied PSP MP3 (SHA-256 matches V5.0), retaining mono, 16,384 Hz, four bits per sample, 7.4 kHz low-pass, full peak normalization and the original master volume. The quantizer uses first-order error feedback (0.85 coefficient, bounded to +/-0.75 LSB), seeded small triangular dither (+/-0.18 LSB) and saturation to the valid 0–15 range. Compared with V5.0's plain rounding, Welch-estimated quantization-error power integrated below 4 kHz fell from -27.75 to -34.15 dBFS (6.40 dB improvement); full-band error rose from -26.94 to -24.92 dBFS. These are offline PCM measurements, not analog-output recordings. SFX data and mixer are unchanged. The music may sound cleaner or brighter/noisier depending on hardware. ROM remains 4 MiB.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output `20Q-V5.1.gb`. Run `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, and `python3 tests/verify_sfx.py`. The native comparison harness (`tests/comparison 0 0`) produced byte-identical results for all 3,083 targets versus V5.0's included selfplay.csv. All ordinary/category cells, PCM blocks, effect assets, mixer combinations, menu and inference regression tests, and ROM checksums passed. Game data banks 1–61 and effect banks 217–255 are byte-identical to V5.0. GBDK emitted no warnings or errors. No real hardware or audio emulator test was performed.

## V5.2 — Noise-shaped sound effects

Based directly on V5.1. All four original PSP VAG sound effects were decoded again and quantized with the same bounded first-order error-feedback coefficient (0.85) and deterministic TPDF dither (+/-0.18 LSB) used for V5.1 music, with independent reproducible seeds. Sample rate, normalization, durations, bank layout, mixing and playback driver remain unchanged. To regenerate the effects, run `python3 full/convert_sfx.py /path/to/original/Audio`. Build using `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output: `20Q-V5.2.gb`.

The training data and music banks are byte-identical to V5.1. Only the title/version bytes, checksums and six effect banks differ. All 3,083 deterministic self-play rows match V5.1. Encoded quantization error power below 4 kHz decreased by 8.31 dB (move), 5.81 dB (select), 4.56 dB (win) and 6.42 dB (lose), measured against the filtered peak-normalized original using a Welch PSD estimate. Noise shaping shifts some error toward higher frequencies. Audible hardware output has not been tested.

## V5.3 — 32,768 Hz oversampled PCM (experimental)

Derived directly from V5.2. The game logic and data banks 1–61 are unchanged; title and credits version strings are updated. 8 MiB MBC5 ROM, mono 4-bit PCM, single CH3, full peak normalization, same 7.4 kHz input low-pass and 35 Hz high-pass. Original PSP music and all four VAG effects were decoded at 32,768 Hz and encoded using bounded second-order error feedback (1.5, -0.6) and deterministic +/-0.12 LSB triangular dither. Music uses banks 80–384, effects use banks 64–73. The audio ISR writes both MBC5 bank registers for music, explicitly clears the upper bit for effects and restores the foreground's low-bank selection before returning. Foreground game code uses only banks below 256.

Timer reload 192 at 65,536 Hz yields 1,024 nominal 32-sample blocks/sec. CH3 period 57 produces an in-block fetch rate of approximately 36,792 Hz, with 448 clocks reserved per block for refill/retrigger and jitter. This is not uniform 32,768 Hz physical DAC output. The existing 320-clock wave upload remains. The mixer uses the identical round-half-up nibble average via `(music | effect) - (((music ^ effect) & 0xee) >> 1)`, with a two-byte unrolled loop. Actual linked mixer tested for all 65,536 inputs: 1,768 clocks/call (V5.2 2,344). At 1,024 calls/sec, mixer alone is 43.16% of the DMG clock while effects overlap music; total ISR, LCD waits, and inference performance are not hardware measured. The audio rate is twice V5.2, so CPU overhead will increase despite mixer improvement.

Offline Welch error-power comparison against each encoder's normalized source: below 4 kHz V5.2 -34.14 dBFS, V5.3 -47.87 dBFS; below 7.4 kHz -26.74 vs -36.15 dBFS; full-band -24.92 vs -22.87 dBFS. High-frequency noise is not removed and may remain audible. No APU or hardware audio test performed; potential interrupt overruns, retrigger artifacts and hardware compatibility are unresolved.

Build with GBDK 4.4.0: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. PCM data is included. To regenerate, install ffmpeg, numpy and numba, then run `python3 full/convert_audio.py /path/to/original.mp3` and `python3 full/convert_sfx.py /path/to/original/Audio`. Tests: `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`, and `./tests/comparison 0 0`. The included selfplay.csv matches this build's deterministic native harness output byte-for-byte. The host tests do not execute the complete DMG game or APU.

## V5.4 — automatic GBC double speed

Derived directly from V5.3.1, retaining its VRAM-safe timer ISR and unchanged PCM/SFX payloads and inference engine. Header byte 0x143 is 0x80 (DMG/CGB compatible). Startup detects CGB hardware using GBDK's `_cpu` and calls `cpu_fast()` before audio starts. Title and credits display GBC in native CGB mode and DMG otherwise. CGB background palette 0 uses four grayscale shades; both attribute maps are initialized to zero with LCD disabled. DMG graphics initialization is unchanged.

PCM timer TAC=0x06; TMA/TIMA=192 at normal speed (65536 timer ticks/sec), 128 when KEY1 confirms double speed (131072 ticks/sec). Both schedule nominally 1024 32-sample blocks/sec. CH3 does not double speed: its in-block period is 57 base clocks units on DMG, 60 in fast mode, leaving 448 or 256 base CPU clocks of nominal block margin respectively. Actual output cadence and pitch are not measured; retrigger timing and LCD synchronization still introduce possible artifacts. The 320 CPU-clock wave RAM transfer takes half the real time in double speed. No changes to encoded audio or mixer. Hardware/emulator speed-switch behavior, actual UI rendering, and performance remain untested; native tests are not a hardware simulator.

## V5.5 — LQ / HQ / Off audio modes

Based on V5.4. At startup native GBC mode enables double-speed CPU and selects HQ; DMG selects LQ. Title Left/Right cycle backward/forward through Off, LQ and HQ. Switching modes restarts the music loop and cancels any pending effect; Off leaves sound effects enabled at LQ and stops the audio timer when idle. Settings are not persisted across power cycles. HQ uses the unchanged original 32,768 Hz PCM payload and wave-channel rate. LQ uses nominal 16,384 Hz, 4-bit PCM: each byte of the HQ stream holds two samples, averaged with round-half-up using a 256-byte lookup table in WRAM at DC00–DCFF. Pairs of bytes are combined into packed LQ output. The final odd HQ block is downsampled and padded with 16 center-level output samples to avoid reading beyond the loop. The compiled downsampler temporarily uses SP to read ROM in pairs with interrupts disabled, restoring SP and all saved registers before return; static-data bounds are checked at build time and 768 bytes remain above the table for the stack (maximum runtime stack depth has not been measured). The two-tap average is only a basic anti-alias filter, and its rounding and requantization can make LQ sound different from V5.2.

A cache of the four downsampled effects occupies formerly unused banks 74–79 (98,304 allocated bytes); the music is never duplicated. This avoids resampling both streams inside one interrupt. HQ music and HQ SFX bytes, training-data banks and the remaining free ROM tail are identical to V5.4. Nominal timer interrupts are 512/s in LQ and 1024/s in HQ at either CPU speed. LQ CH3 period is 121 on DMG, 124 in double-speed mode. The existing mixer is unchanged (1,768 clocks per call); the linked LQ downsampler takes 1,396 clocks/full block, including register preservation and return but excluding the caller. Overall CPU savings depend on ISR bookkeeping, LCD synchronization and effect activity and have not been measured on a hardware emulator or physical device. A map drawing-only helper was moved to bank 62 to make room in fixed ROM; map computation and graphics are unchanged. Hardware playback, stack depth and runtime CPU speed remain to be tested.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output `20Q-V5.5.gb`. `pack_lq_sfx.py` automatically creates the LQ effects from the supplied original HQ PCM before linking. Verify: `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`, `python3 tests/verify_lq.py`.

## V5.5.1 — HQ effects with music off

Off now selects the same original HQ sound effects and timer cadence as HQ on both DMG and GBC. No music is read or mixed in Off, and the timer still stops when effects finish. LQ and HQ music behavior, stored PCM and inference code are unchanged. Build and verification commands above are unchanged; output is `20Q-V5.5.1.gb`.

## V5.6 — faster mixer and conditional VRAM synchronization (experimental)

Derived from V5.5.1. The packed-nibble round-half-up arithmetic is unchanged, but the SM83 assembly mixer uses HL-indirect ALU operands, a 16-byte-aligned effect pointer (incrementing E only within the block), and an eight-byte unroll. The complete 16-byte mixer call takes 1,240 CPU clocks including register preservation and return, versus 1,768 in V5.5.1. A full 16-byte unroll would overflow the fixed ROM bank with the retained LQ implementation, so it was not used. This reduces the estimated mixer-only DMG CPU share during HQ effects from 43.16% to 30.27%. It is not a measurement of whole-game or hardware performance.

A volatile foreground flag bypasses the ISR's LCD/HBlank synchronization only during explicitly marked VRAM-free sections (button wait, scoring, ranking, question selection and category scoring). The original synchronization is retained during all UI/graphics operations and other unmarked code. Interrupts remain enabled during these calculations. This is a conservative alternative to masking interrupts around every VRAM store; it needs real hardware/emulator validation for timing and rendering. The audio payloads, timer rates, CH3 transfer routine, GBC fast mode, defaults, LQ mode and Off-mode HQ effects are retained for A/B testing. The only changed ROM banks are 0, 62 and 63. No audio data or training data changed. No changes to inference rules.

Build with GBDK 4.4.0: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Output: `20Q-V5.6.gb`. Run `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`, `python3 tests/verify_lq.py`, `./tests/comparison 0 0` and `cc -O2 -Itests/audio_mock tests/test_off_hq.c -o /tmp/test_off_hq && /tmp/test_off_hq`. Host and linked routine tests are not full hardware emulation. Real audio quality, ISR timing, VRAM integrity and gameplay speed need hardware testing.

## V5.6.1 — sound effect drain fix
When music is Off, the timer now stays enabled through the final output block. On the following interrupt, if no new sound is queued, the driver disables NR30 (wave DAC) before stopping TAC. Previously it stopped TAC immediately after outputting the last block, leaving CH3 repeating it. This bug was also present in V5.5.1. No changes to the mixer, audio assets, LQ/HQ options or inference engine. Run `python3 tests/test_pcm_drain.py` to exercise the actual ISR C control flow against mocked registers; this is not physical APU emulation.

## V5.6.2 — self-play thinking indicator
Self-play now replaces the automatic response row with `Thinking...` after the existing 45-frame response display, and waits one VBlank before stepping the inference engine. This applies to questions and guesses. The banked helper in opening.c keeps the fixed bank within its size limit; the B cancel behavior during the response display is unchanged. Initial category and manual play retain their existing behavior. No inference, mixer or audio data changes. The host UI regression exercises a complete deterministic self-play round and checks the padded thinking row at each transition. Real hardware display timing remains untested.


## V5.7 — HQ-only audio
Derived from V5.6.2. Both DMG and GBC default to HQ music (nominal 32,768 Hz, mono 4-bit PCM); either Left or Right toggles Music On/Off on the title screen. Off still plays all four HQ effects and shuts down the wave channel and timer after the final effect block drains. The LQ downsampler, lookup table (256 bytes of reserved WRAM), effect cache (six ROM banks, 98,304 bytes), and sample-rate selection logic are removed. HQ payloads, optimized mixer, VRAM protection, GBC double speed, self-play indicator and inference are retained. Switching music restarts the soundtrack and cancels pending effects, as before. Build with `GBDK_HOME=/path/to/gbdk sh full/build.sh` to produce `20Q-V5.7.gb`. Run `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`, `python3 tests/test_pcm_drain.py`, `./tests/comparison 0 0`, and `cc -O2 -Itests/audio_mock tests/test_off_hq.c -o /tmp/test_off_hq && /tmp/test_off_hq`. Historical LQ-specific test instructions above apply to older versions only. Actual APU playback and VRAM timing remain untested for this revision.

## V5.7.1 — consistent self-play status spacing
The automatic opening category now draws `Self-play: <answer>` on row 15 and `B Stop Self-Play` on row 16, leaving row 17 empty, just like subsequent questions and guesses. The opening Thinking message overwrites all 20 tiles of the status row. The opening 90-frame pause and subsequent 45-frame pauses are unchanged. Host UI tests check the layout on every response/Thinking frame of a deterministic round. No audio, inference rules or data changes. Build with `GBDK_HOME=/path/to/gbdk sh full/build.sh` to produce `20Q-V5.7.1.gb`. Hardware rendering has not been tested.

## V5.8 — adaptive-gain listening experiment
HQ is the default and uses the original full 304.69-second soundtrack. Left/right cycles Off, HQ and Adaptive. Adaptive loops the first 60 seconds, with 32-byte aligned records in banks 385–504 containing 16 original-format PCM bytes, an NR50 gain byte and 15 padding bytes. Gains 1–8 are selected offline with local peak headroom and smoothing. Output writes the gain while CH3 is disabled before loading wave RAM. Effects always use the original HQ fixed-gain path; during an effect the synchronized original HQ music blocks are mixed, then adaptive music resumes. This may cause audible changes at effect boundaries. Gain changes and CH3 retriggers can produce transients not included in the ideal encoder measurement. This is an A/B experiment, not a claim of improved physical output. Generate the adaptive asset using `python3 full/convert_adaptive.py /path/to/original.mp3`; then build using `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Original full music and effect assets are included and unchanged. Run `sh tests/run_v48.sh`, `python3 tests/verify_pcm.py`, `python3 tests/verify_sfx.py`, `python3 tests/test_pcm_drain.py`, and `python3 tests/verify_adaptive.py`. Hardware playback not tested.

## V5.9 — full adaptive audio and 8:1 dynamics compression
Both hardware modes default to adaptive music, with L/R Music On/Off. The full 304.69-second soundtrack and all four effects use 32,768 Hz, 4-bit PCM and per-32-sample gain selection (eight NR50 levels). Original recordings were filtered and compressed offline at 8:1 above -18 dBFS (6 dB knee, 5 ms attack, 100 ms release), with peak normalization after compression. The encoder uses second-order error feedback and dither. Each ROM bank has up to 960 blocks, 16 PCM bytes per block, followed by gain bytes. During simultaneous playback the quieter stream is rescaled to the louder stream's gain using the lookup table in bank 79, then the existing rounded 50/50 mixer combines them. No fixed-gain fallback. The rescaling adds runtime work; complete interrupt timing, gain-switching transients and actual hardware playback are unverified. The remaining contiguous ROM tail is 106 banks (1,736,704 bytes). The training banks and inference results match V5.8. Build with `GBDK_HOME=/path/to/gbdk sh full/build.sh`; the pre-encoded audio assets are included. To regenerate the assets from separately supplied original PSP MP3 and four VAG recordings, run `python3 full/convert_adaptive.py /path/to/original/audio/directory` (requires FFmpeg, NumPy and SciPy). Current verification: `sh tests/run_v48.sh`, `python3 tests/test_adaptive_runtime.py`, `cc -O2 -Itests/audio_mock tests/test_off_hq.c -o /tmp/test_control && /tmp/test_control`. These are host regression tests, not hardware emulation.

## V5.9.1 — adaptive mixer timing fix

The original V5.9 encoded soundtrack, effects, gain metadata, compression and database banks are unchanged. The audio timer is rewritten in fixed-bank SM83 assembly. Short effect streams are pre-normalized for each higher gain and written to banks 406–482; these banks are regenerated by `prescale_effects.py` on every build. The mixer reads the selected effect bank directly and scales the music only when necessary. ROM stack reads are confined to the non-interruptible ISR, with the real stack restored before any call/return. The LCD synchronization policy is retained.

Instruction-level model (includes ISR entry and dispatch, excludes LCD wait and hardware timing): regular mixed blocks 2916 cycles at equal gain, 3028 when the effect is quieter, and 3488 when the music is quieter, versus V5.9's 4112/4808/4820 respectively. Worst tested synthetic bank/wrap case: 3796 clocks, versus 5140 previously. Timer period: 4096 DMG CPU clocks. LCD synchronization can still add delay. Hardware testing is required.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Verify: `python3 tests/test_adaptive_runtime.py` and `sh tests/run_v48.sh`. The CPU test exercises all gain pairs at boundaries and every original effect block in both mixed and effect-only modes, with byte-exact reference comparison. `selfplay.csv` is inherited from V5.9; inference source is unchanged. The original PSP audio need not be decoded again. 29 unused tail banks (475136 bytes).
