"""Export the Q/W trace from one Q3 AP run as queue.csv and queue.pdf."""

import argparse
import csv
from pathlib import Path
import re

FLOW = re.compile(
    r"\[(\d+) ms\]\[(q3-(?:fast|slow))\] FLOW event=([\w-]+) seq=\d+ "
    r"length=\d+ ack=(\d+) Q=(\d+) W=(\d+) ack_bytes=-?\d+"
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    rows = []
    for line in args.log.read_text(errors="replace").splitlines():
        if match := FLOW.search(line):
            ms, run, event, ack, q, w = match.groups()
            row = (run, int(ms), event, int(ack), int(q), int(w))
            # A replay carries exactly the original timestamps and fields.
            if row in rows:
                continue
            if rows and (rows[-1][1] > row[1] or rows[-1][0] != run or
                         (event == "accepted" and int(ack) == 1)):
                parser.error("select a single reset cycle or complete replay from the log")
            rows.append(row)
    if not rows:
        parser.error("no Q3 AP FLOW events found")
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    directory = args.log.parent
    with (directory / "queue.csv").open("w", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(("run_id", "receiver_ms", "event", "ack", "Q", "W"))
        writer.writerows(rows)
    figure, axis = plt.subplots(figsize=(9, 4))
    times = [row[1] for row in rows]
    for index, label in ((4, "Occupied slots (Q)"), (5, "Advertised window (W)")):
        axis.step(times, [row[index] for row in rows], where="post", label=label)
    axis.set(xlabel="Receiver local time (ms)", ylabel="Slots", yticks=range(9),
             title=rows[0][0])
    axis.legend()
    figure.tight_layout()
    figure.savefig(directory / "queue.pdf")


if __name__ == "__main__":
    main()
