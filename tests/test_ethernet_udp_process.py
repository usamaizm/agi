#!/usr/bin/env python3
"""Exercise the AGI UDP provider between two independent OS processes."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
BINARY = ROOT / "tests" / "test_ethernet_udp"

def main():
    receiver = subprocess.Popen(
        [str(BINARY), "--receiver", "0"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True, bufsize=1,
    )
    try:
        ready = receiver.stdout.readline().strip()
        if not ready.startswith("READY "):
            raise RuntimeError(f"receiver did not become ready: {ready!r}")
        port = ready.split()[1]
        sender = subprocess.run(
            [str(BINARY), "--sender", port],
            capture_output=True, text=True, timeout=5,
        )
        if sender.returncode != 0:
            raise RuntimeError(f"sender failed: {sender.stderr}")
        output, errors = receiver.communicate(timeout=7)
        if receiver.returncode != 0 or "RECEIVED" not in output:
            raise RuntimeError(f"receiver failed: {output} {errors}")
        print("test_ethernet_udp_process: independent processes exchanged a typed message")
    finally:
        if receiver.poll() is None:
            receiver.kill()
            receiver.wait()

if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.TimeoutExpired) as error:
        print(error, file=sys.stderr)
        raise SystemExit(1)
