[PLANS]
- 2026-11-24T16:16:07Z [USER] Implement Assignment 4 Q1 AP and separately selectable transmitter; group 10. Create data/q1 through q5 for evidence. Upload not requested.

[DECISIONS]
- 2026-11-24T16:16:07Z [USER] Use custom transport over raw IPv4 protocol 253, no TCP/UDP. Supersedes previous TCP-client task.
- 2026-11-24T16:16:07Z [CODE] PlatformIO ap (default) and transmitter environments select roles in src/main.cpp; shared packet codec in include/transport.h. SSID CS640-A4-10; AP 192.168.4.1/24, DHCP; Step 1 only, no ACKs.

[PROGRESS]
- 2026-11-24T16:16:07Z [CODE] Implemented CRC, IHL parsing, eight-slot queue, separate tasks, predictable 20 messages, two-second first delay, 100 ms send spacing, decoded header and application verification logs. Added data/q1–q5 evidence guides and unmeasured Q5 CSV template.

[DISCOVERIES]
- 2026-11-24T16:16:07Z [TOOL] Arduino softAPConfig enables AP; initialize stack in STA mode and create socket/tasks before AP configuration. Cppcheck 2.17.1 default branch limit returned nonzero; exhaustive analysis passes.

[OUTCOMES]
- 2026-11-24T16:16:07Z [TOOL] Both container builds, cppcheck role variants, C++ packet tests, and diff whitespace checks passed. Summary and source hashes in data/q1/software-validation.txt. Assignment PDF reread against implementation/checklists.
- 2026-11-24T16:16:07Z [CODE] No board flashed; hardware evidence and Q1 report answer still require real board runs. Q2–Q5 firmware not implemented. Existing report unchanged. Previous TCP source backed up to /tmp/assignment4-previous-tcp.cpp.

- 2026-11-24T16:33:36Z [USER] Requested automatic serial log saving during live reception.
- 2026-11-24T16:33:36Z [CODE] Evidence directory now logs/ (supersedes data/ paths above). Configured q1_log monitor filter in platformio.ini; monitor/filter_q1_log.py writes unique role/UTC files under logs/q1 and flushes every receive chunk. Existing monitors require restart; earlier output cannot be recovered automatically. Firmware unchanged.
- 2026-11-24T16:35:17Z [TOOL] Reviewed entire logs/q1/ap-20261124T163355.884120Z.log: 20 CRC-passing RX packets, but app expected 21–40 for messages 1–20 and all verification FAIL. Missing startup/header decode and transmitter log. AP state was not reset for this transfer; fresh capture with both boards reset required for Q1 evidence.
- 2026-11-24T16:39:57Z [USER] Requested fuller logging/code changes to obtain Q1 evidence.
- 2026-11-24T16:39:57Z [CODE] Firmware a4-q1-v2 adds mutex-serialized lines, 48 KiB RAM transcript with serial l replay/r restart, every DATA header/CRC, enqueue outcome, explicit wait timing, initial delay measurement, successful sends and extra-delivery warning. No automatic run reset or transport changes.
- 2026-11-24T16:39:57Z [TOOL] Both v2 builds, cppcheck role variants and packet tests passed. Saved software-validation-v2.txt. Firmware not flashed; on-board replay and fresh Q1 evidence pending. Both boards require v2 upload. RAM transcript does not survive reset.
- 2026-11-24T16:40:56Z [USER] Requested Git conflict resolution and push. Merged origin/main rename commit with local v2 commits; resolved logs/q1/README.md retaining expanded capture/replay instructions. No firmware merge changes.
- 2026-11-24T16:44:35Z [TOOL] New ap-20261124T164219.120521Z.log has 20 verified messages/27757 bytes, seq1 CRC a97695ad, final 17-byte CRC 908243ee. Complete RAM replay appended during review (truncated=no), recovering startup and first WAIT at 1246 ms; delivery 76529 ms. Replay duplicates are not new arrivals. Existing transmitter log predates new AP capture; same-run matching UNCONFIRMED, current sender delay evidence still needed.
- 2026-11-24T16:46:04Z [USER] Requested logs/q1/q1.log compilation. [CODE] Created annotated Q1 answers, decoded header, timing calculations, blocking-call citation, source hashes and full byte-preserved AP/transmitter logs; same-transfer pairing explicitly unconfirmed and replay duplicates explained. Original logs unchanged; compilation verified against sources.
- 2026-11-29T16:17Z [CODE] Q2 implemented in ap/transmitter plus matching _loss and _corrupt environments. Eight shared sender slots, fixed four-packet window after ACK 1, cumulative ACKs, 500 ms Go-Back-N recovery. Q1 preserved at 2243a0c. Monitor saves to logs/q2/{normal,loss,corrupt}.
- 2026-11-29T16:17Z [TOOL] All six container builds, cppcheck for both roles, host packet tests, and six monitor path/flush checks passed. No board flashed; live traces pending.
- 2026-11-29T16:20Z [TOOL] AP normal capture shows 20 verified deliveries and 27757 bytes. Only one USB serial port visible; no transmitter file present. Set monitor DTR/RTS inactive for late attachment and documented powered-board replay.
- 2026-11-29T16:28Z [TOOL] AP loss capture confirms injected DATA 3 drop, repeated ACK 2 for DATA 4–6, later acceptance of DATA 3, ACK 20 and 27757-byte PASS. Sender-side timeout and completion are on the other machine and remain unverified locally.
- 2026-11-29T16:30Z [TOOL] AP corrupt run delivered DATA 20 once, verified all 27757 bytes, and re-ACKed duplicate DATA 20. Sender CRC rejection, timeout and completion remain unverified locally.
- 2026-11-29T16:37Z [TOOL] Fast-forwarded main to origin/main at 1156449, importing transmitter logs alongside local AP captures.
- 2026-11-29T16:39Z [CODE] Q3 fast/slow environments implement N=32, synchronized queue and ACK updates, monotonic sender limit and automatic logs/q3 capture. No initial fill pause. Plot script exports AP events as CSV and PDF.
- 2026-11-29T16:39Z [TOOL] Q2 base roles and four Q3 builds passed, as did cppcheck, both packet-test configurations, monitor path checks and synthetic CSV/PDF export. No flashing or Q3 hardware measurements.
- 2026-11-29T16:42Z [TOOL] First fast AP capture shows application-task stack canary panic before completion. Q3 AP application stack increased from 4096 to 8192 bytes; both AP builds, cppcheck and packet tests pass. Hardware rerun pending.
- 2026-11-29T16:47Z [TOOL] New fast Q3 AP log 164332 verified all 32 messages and 45277 bytes, drained to Q=0 W=8, and reached its summary without a panic. Matching sender completion remains unverified locally.
- 2026-11-29T16:48Z [USER] The 164332 capture paired the fast AP with the slow transmitter environment. Receiver PASS stands; user is rerunning with matched environments for Q3 evidence.
- 2026-11-29T16:59Z [CODE] Q4 ap_q4 and transmitter_q4 implement monitoring under logs/q4/loss, paused reads, AP command 1 after sender ACK (8,0), one dropped (8,1), periodic 500 ms repeats and automatic resume on accepted DATA 9.
- 2026-11-29T16:59Z [TOOL] Six Q2/Q3/Q4 builds, Q4 cppcheck roles, 32-message codec and repeat timer tests, monitor path/flush checks passed. Hardware Q4 run pending.
- 2026-11-29T17:01Z [TOOL] Integrated Q3 transmitter logs from a9970e7 with Q4 code at 79c6b4d. Sole conflict was generated monitor bytecode, rebuilt from Q4 source.
- 2026-11-29T17:03Z [TOOL] Second Q4 AP reset cycle shows one read at 15544 ms, replacement ACK (8,1) at 16044 ms, DATA 9 accepted at 16133 ms and 32-message/45277-byte PASS. Matching transmitter evidence remains on the other machine, unverified here.
- 2026-11-29T17:09Z [CODE] Q5 ap_q5/transmitter_q5 support selecting F1–L3 after each reset, streamed 512-message trials, independent seeded loss on valid L arrivals, summary counters, and CSV/table processing. No boards flashed or measurements recorded.
- 2026-11-29T17:09Z [TOOL] Both Q5 builds and Q2/Q4 role regressions passed, plus Q5 cppcheck, packet/window tests, monitor paths and a synthetic nine-trial CSV/table check including failure.
