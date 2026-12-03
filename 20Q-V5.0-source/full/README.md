# 20Q V4.7 — 16,384 Hz PCM edition (Game Boy DMG)

Separate branch derived from V2.1; V2.1 and V3.1 are unchanged. V4 keeps the PSP's two-bit inference flags, all 12 extracted response constants, both matrix orientations, the balanced split formula, and existing UI, search, statistics, self-play, Brain menu and round timeline.

## Build

Use GBDK 4.4.0 and Python 3:

    GBDK_HOME=/path/to/gbdk sh full/build.sh

Output: `20Q-V4.7.gb` (4 MiB, MBC5+RAM+battery). No original PSP executable is included or needed for the build. The old V2 writeup generator is no longer invoked by the build.

## Current V4.5 Thinking rules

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
