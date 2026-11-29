# Q3 — receive-window flow control

Firmware `a4-q3-v1` sends 32 messages with no injected faults or initial fill pause.

| Run | AP environment | Transmitter environment | Serial log directory |
| --- | --- | --- | --- |
| Fast, 0 ms | `ap_q3_fast` | `transmitter_q3_fast` | `logs/q3/fast/` |
| Slow, 100 ms | `ap_q3_slow` | `transmitter_q3_slow` | `logs/q3/slow/` |

Upload the matching environments on the two machines, then open each board's monitor with that same environment and USB port. Reset the AP, wait for `AP READY`, then reset the transmitter. Each monitor saves on its own machine. Completion requires `TX complete valid ACK 32` and `APP SUMMARY messages=32 bytes=45277 order/length/every-byte=PASS`.

Each AP `FLOW` line records a synchronized queue event and its ACK attempt (`ack_bytes=20` indicates a successful local send). For each captured AP log, run `python3 scripts/plot_q3.py PATH_TO_AP_LOG` with Matplotlib installed. It writes `queue.csv` and a step plot `queue.pdf` next to the log. Supply one reset cycle per input; a complete RAM replay can be used on its own. On the sender, use `R_before`, `R`, `highest` and the following first-send lines to identify newly permitted packets.

Save fast and slow run directories, each with `ap.log`, `transmitter.log`, and
`notes.md`. N=32, queue capacity=8, no injected faults; application delay is
0 ms or 100 ms. Record any initial pause used to fill all eight receive slots.

Capture queue occupancy Q and advertised Window W=8-Q with receiver-local
timestamps, ACK events, application reads, and sender limit R changes. Save
`queue.csv` with columns `run_id,receiver_ms,event,ack,Q,W` and a plotting script
plus exported plot showing both filling and draining. Keep source log line
references in notes.

Annotate one ACK before its corresponding application read, a Window=0 event,
and resumption after space opens. Select a sender ACK (a,w), show resulting
R=max(R,a+w), and identify newly allowed sequence numbers. Compare fast/slow
runs and explain prevention of overflow. Show ACK 32 and exactly 32 verified
messages. Retain the checkpoint code version.
