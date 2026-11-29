# Q2 — pipelining and Go-Back-N

Firmware `a4-q2-v1` is implemented. Hardware evidence is pending.

| Run | AP environment | Transmitter environment | Automatic log directory |
| --- | --- | --- | --- |
| Normal | `ap` | `transmitter` | `logs/q2/normal/` |
| Drop first DATA 3 | `ap_loss` | `transmitter_loss` | `logs/q2/loss/` |
| Corrupt first ACK 20 | `ap_corrupt` | `transmitter_corrupt` | `logs/q2/corrupt/` |

For each board, select its environment from the same row. Upload and open a separate monitor with its USB port:

```sh
pio run -e ENV -t upload --upload-port PORT
pio device monitor -e ENV --port PORT
```

Each monitor captures only its own USB port. If only the AP has a monitor, the sender transcript stays in the transmitter's RAM. To recover it, keep the transmitter powered, attach its USB data port, open the matching transmitter monitor, and type lowercase `l`. Opening the monitor uses inactive DTR and RTS. Resetting or uploading clears the saved transcript. If the transmitter uses another computer, its monitor saves under that computer's project directory.

Reset the AP, wait for AP READY, then reset the transmitter. Each open monitor prints its save path and flushes incoming output to a unique environment/UTC file. Repeat runs get separate files. Use the two files from the same reset cycle. Type `l` to replay the RAM transcript if a monitor opened late. Count each event once. The sender reports completion on valid ACK 20 or failure after 180 seconds. Check the AP independently for the 20-message, 27,757-byte PASS summary.

Save separate run directories for normal delivery, first-copy DATA 3 loss,
and first ACK 20 corruption. Reset both boards per run. N=20, sender slots=8,
receiver slots=8, fixed advertised Window=4, oldest-outstanding timer=500 ms.
Remove Step 1's 100 ms send delay. Corrupt ACK 20 by XORing header byte 15 with
0x01 without recalculating CRC; no other faults in that run.

Keep the two unedited timestamped logs and add a separate annotated `notes.md`. Identify the concurrent outstanding packets; repeated ACK 2,
out-of-order discards, timeout and retransmitted range after losing DATA 3;
and received/recomputed CRC of the bad ACK, rejection before sender-state
changes, and retransmission without duplicate application delivery. Compare
500 ms with timestamps from one board. Show valid ACK 20 and exactly 20 verified
application deliveries. Preserve the code version used for these runs.
