# 20Q V4.4 — Balanced PSP-derived edition (Game Boy DMG)

Separate branch derived from V2.1; V2.1 and V3.1 are unchanged. V4 keeps the PSP's two-bit inference flags, all 12 extracted response constants, both matrix orientations, the balanced split formula, and existing UI, search, statistics, self-play, Brain menu and replay tools.

## Build

Use GBDK 4.4.0 and Python 3:

    GBDK_HOME=/path/to/gbdk sh full/build.sh

Output: `20Q-V4.4.gb` (1 MiB, MBC5+RAM+battery). No original PSP executable is included or needed for the build. The old V2 writeup generator is no longer invoked by the build.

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


## V4.4 release

V4.4 promotes the V4.3-NC experiment without changing its inference logic. The leading-object confirmation selector is disabled; balanced selection and fallback remain active. The previous-leader ranking bonus, counted-question handling, category scoring, early-guess thresholds, and other V4.3 rules are unchanged. Title, credits and ROM header identify V4.4.

The prior 49,328-game no-confirmation benchmark returned 24,965 correct first guesses and 37,516 eventual wins (76.05%); 37,094 wins occurred within 30 physical prompts. These are synthetic-player results, not real-human accuracy. A partial fresh deterministic rerun matched the earlier experiment on every complete compared row.

Build: `GBDK_HOME=/path/to/gbdk sh full/build.sh`. Verify and run current regression suite: `sh tests/run_v44.sh [optional decrypted PSP ELF path]`. The original confirmation test is retained for historical reference only and is not part of the V4.4 suite. GBDK reports optimizer and unreachable-code warnings because the experimental confirmation branch is disabled at compile time; no errors. Physical hardware testing is outstanding.
