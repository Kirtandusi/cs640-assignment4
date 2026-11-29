"""Save every monitor session without changing the displayed serial output."""

from datetime import datetime, timezone
from pathlib import Path

from platformio.device.monitor.filters.base import DeviceMonitorFilterBase


class Q2Log(DeviceMonitorFilterBase):
    NAME = "q2_log"

    def __call__(self):
        stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
        role = self.environment or "unknown"
        mode = role.partition("_")[2] or "normal"
        question = "q3" if mode.startswith("q3_") else "q2"
        directory = Path(self.project_dir or Path.cwd()) / "logs" / question / mode.split("_")[-1]
        if mode == "q4":
            directory = Path(self.project_dir or Path.cwd()) / "logs" / "q4" / "loss"
        if mode == "q5":
            directory = Path(self.project_dir or Path.cwd()) / "logs" / "q5"
        directory.mkdir(parents=True, exist_ok=True)
        path = directory / f"{role}-{stamp}.log"
        previous = getattr(self, "_log", None)
        if previous:
            previous.close()
        self._log = path.open("x", encoding="utf-8", newline="")
        print(f"--- Saving serial output to {path}")
        return self

    def rx(self, text):
        self._log.write(text)
        self._log.flush()
        return text

    def __del__(self):
        log = getattr(self, "_log", None)
        if log:
            log.close()
