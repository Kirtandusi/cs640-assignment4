# Q5 — final evaluation

Firmware `a4-q5-v1` implements all three conditions. Hardware measurements are pending.

1. Upload `ap_q5` and `transmitter_q5` to their respective boards once, then open the matching monitors. After each reset, each board waits for a two-character trial selection.
2. Type `F1` on the AP and wait for `AP READY`. Type `F1` on the transmitter to start. Use the same procedure for F2, F3, S1–S3 and L1–L3, resetting both boards each time. The L trials use xorshift32 seeded by the trial number times 2654435769 modulo 2³². Each valid arrival gets a new draw.
3. Wait for the AP's `Q5 AP` summary and the transmitter's `Q5 TX` summary. Both monitors save timestamped files under `logs/q5/` on their own machine. The transmitter stops at ACK 512 or the 180-second deadline. On failure, immediately type `s` on the AP for its partial counters and elapsed time. Zero elapsed means no DATA has been accepted yet. Type lowercase `l` after a trial to recover its RAM transcript.
4. Gather both logs. From the repo root, record the trial using the run ID printed in square brackets:

   ```sh
   python3 scripts/q5_results.py --record q5-f-01 PATH_TO_AP_LOG PATH_TO_TRANSMITTER_LOG
   ```

   Add `--failed` for an observed failure, including a receiver missing the 180-second cutoff. The script updates the matching CSV row and prints the condition summaries. Run it without arguments to regenerate the table. Use a separate monitor session or extract a single reset cycle if the same trial ID was repeated in one file; preserve the originals.

 `trials.csv` contains
nine configuration rows only; blank result fields mean unmeasured.

Run F (0 ms application delay, no loss), S (100 ms, no loss), and L (0 ms,
independent 5% DATA-arrival loss including retransmissions), three times each.
N=512; payload bytes=746077; queue/sender slots=8; both timers=500 ms. Keep board
positions and Wi-Fi settings fixed. Reset both boards for every trial. Disable
per-packet printing and other fault hooks. Record PRNG and a distinct seed for
each L run. Drop before transport state changes; count injected drops separately.

For each run save `ap.log`, `transmitter.log`, configuration/code version, and
summary counters. Fill `trials.csv` only from actual measurements. AP duration
starts at first DATA acceptance and ends after verification of the last payload.
Success requires valid sender ACK 512 and all 512 messages received in order,
exactly once, with correct bytes. Goodput=746077/Tapp in bytes/s for successful
runs only. For failures use N/A goodput, elapsed time, and partial counts; stop
at 180 seconds from first send. Do not derive timings across board clocks.

Save analysis script/calculations and a summary table: for F/S/L report success
count out of 3, median and min–max successful goodput (N/A if none), median DATA
retransmissions over all 3 trials, and largest queue occupancy. Include integrity
checks and expected-new-DATA full-queue discards. Explain observed performance,
including similar results if seen, and cite one actual bug fix or correctness
check. Include one photo of both boards with the submission.
