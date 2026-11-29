"""Record a paired Q5 capture and summarize the nine trials."""
import argparse
import csv
import os
from pathlib import Path
import re
from statistics import median
from tempfile import NamedTemporaryFile


def capture(path, run, role):
    lines = path.read_text(errors="replace").splitlines()
    prefix = f"[{run}] "
    configs, summaries = [], []
    replay = False
    for line in lines:
        if "=== SAVED TRANSCRIPT BEGIN" in line:
            replay = True
        if "=== SAVED TRANSCRIPT END" in line:
            replay = False
        if prefix not in line:
            continue
        body = line.split(prefix, 1)[1]
        if body.startswith("firmware="):
            if configs and (not replay or line != configs[-1]):
                raise ValueError(f"{path}: select a single reset cycle for {run}")
            if not configs:
                configs.append(line)
        if body.startswith(f"Q5 {role} "):
            summaries.append(dict(re.findall(r"(\w+)=(\d+)", body)))
    if not configs or not summaries:
        raise ValueError(f"{path}: missing {run} startup or {role} summary; use transcript replay")
    config = dict(re.findall(r"(\w+)=([\w.-]+)", configs[0]))
    return config, {k: int(v) for k, v in summaries[-1].items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", type=Path, default=Path(__file__).resolve().parents[1] / "logs/q5/trials.csv")
    parser.add_argument("--record", nargs=3, metavar=("RUN_ID", "AP_LOG", "TX_LOG"))
    parser.add_argument("--failed", action="store_true", help="mark a deadline or observed hardware failure")
    args = parser.parse_args()
    with args.csv.open(newline="") as src:
        reader = csv.DictReader(src)
        fields = reader.fieldnames
        rows = list(reader)
    if args.record:
        run, ap_path, tx_path = args.record
        row = next((r for r in rows if r["run_id"] == run), None)
        if row is None:
            parser.error("unknown run ID")
        ac, ap = capture(Path(ap_path), run, "AP")
        tc, tx = capture(Path(tx_path), run, "TX")
        if ac["role"] != "AP" or tc["role"] != "transmitter" or ac["condition"] != row["condition"]:
            parser.error("role or condition mismatch")
        if any(ac[k] != tc[k] for k in ("condition", "firmware", "seed", "N", "app_delay", "loss_pct")):
            parser.error("board configurations differ")
        elapsed = ap["elapsed_ms"] / 1000
        complete = ap["deliveries"] == ap["verified"] == 512 and ap["bytes"] == 746077
        success = bool(complete and ap["order"] and ap["integrity"] and ap["unique"] and
                       tx["ack"] == 512 and 0 < elapsed <= 180 and tx["elapsed_ms"] <= 180000 and not args.failed)
        row.update(firmware_version=ac["firmware"], prng=ac["prng"] if ac["loss_pct"] != "0" else "",
                   seed=ac["seed"] if ac["loss_pct"] != "0" else "", success="yes" if success else "no",
                   receiver_elapsed_s=f"{elapsed:.3f}", application_goodput_bytes_s=f"{746077/elapsed:.3f}" if success else "N/A",
                   data_retransmissions=tx["retransmissions"], injected_data_drops=ap["drops"],
                   max_queue_occupancy=ap["peak"], expected_new_data_full_queue_discards=ap["full"],
                   messages_verified=ap["verified"], payload_bytes=ap["bytes"], order_ok=ap["order"],
                   integrity_ok=ap["integrity"], exactly_once_ok=int(ap["deliveries"] == 512 and ap["unique"]),
                   sender_final_ack=tx["ack"], ap_log=ap_path, transmitter_log=tx_path)
        with NamedTemporaryFile("w", dir=args.csv.parent, newline="", delete=False) as dst:
            writer = csv.DictWriter(dst, fields)
            writer.writeheader()
            writer.writerows(rows)
        os.replace(dst.name, args.csv)
    print("condition | successes/3 | median goodput [min, max] B/s | median retransmissions | peak Q")
    for condition in "FSL":
        group = [r for r in rows if r["condition"] == condition and r["success"]]
        if len(group) != 3:
            print(f"{condition}: {len(group)}/3 trials recorded")
            continue
        speeds = [float(r["application_goodput_bytes_s"]) for r in group if r["success"] == "yes"]
        rate = f"{median(speeds):.3f} [{min(speeds):.3f}, {max(speeds):.3f}]" if speeds else "N/A"
        print(condition, f"{len(speeds)}/3", rate, median(int(r["data_retransmissions"]) for r in group),
              max(int(r["max_queue_occupancy"]) for r in group), sep=" | ")


if __name__ == "__main__":
    main()
