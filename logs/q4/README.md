# Q4 — recovery from one lost window update

Use `ap_q4` and `transmitter_q4` on their respective boards. Select the same environments for the monitors. Each monitor automatically saves a timestamped role log in `logs/q4/loss/` on its own machine.

Reset the AP, wait for AP READY, then reset the transmitter. The AP starts with application reads paused. When the **transmitter** prints `ACK (8,0) confirmed; outstanding=0`, type the digit **1 once in the AP monitor**. This releases one application read. The AP resumes normal reads automatically only after accepting DATA 9. Leave both boards running until the transmitter confirms valid ACK 32 and the AP verifies all 32 messages (45,277 bytes). Type lowercase `l` to replay a board's transcript if needed.

The AP's `FLOW event=periodic` lines distinguish timer-driven window updates from `FLOW event=read`. Use the AP's local timestamps to measure the interval. The transmitter logs the deliberate drop and the R change when the replacement arrives. Hardware evidence is pending.

N=32, eight slots, 500 ms periodic window updates, all other faults disabled.
Save unedited `ap.log`, `transmitter.log`, and annotated `notes.md` in a run-ID
directory. Preserve the checkpoint code version and manual-read controls used.

Required trace in order:
1. Pause application reads; fill queue; sender receives ACK (8,0), with no
   outstanding DATA.
2. Read exactly one message; drop the first ACK (8,1) at the sender. Keep reads
   paused so another application read cannot generate the recovery update.
3. Automatic periodic ACK (8,1) arrives; sender transmits DATA 9; its acceptance
   stops repeats for Z=8. Do not reset or manually send a recovery packet.
4. Resume application reads and finish: valid ACK 32 and 32 verified messages.

Explain why unchanged ACK number 8 plus Window 1 permits DATA 9. Cite timestamps
and read events proving a periodic repeat, not another read, broke the stall.
