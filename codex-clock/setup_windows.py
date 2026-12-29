"""Interactive Windows setup for the SmallTV-Ultra release bundle."""
import argparse
import hashlib
import http.client
import json
from pathlib import Path
import subprocess
import sys

if sys.version_info < (3, 10) or sys.platform != "win32":
    sys.exit("Use Windows with Python 3.10 or newer from python.org.")

from clock import lan_address, request
from auto_bridge import TASK

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def run(script, *args):
    subprocess.run([sys.executable, str(HERE / script), *args], check=True)


def setup():
    print("ChatGPT Desk Clock | SmallTV-Ultra v17")
    print("1. Pair the Windows bridge and start it at sign-in")
    print("2. Upgrade a clock already running ChatGPT Ultra")
    print("3. Show first-install instructions for factory firmware")
    print("4. Restart an existing Windows bridge")
    choice = input("Choose 1-4 (Enter to quit): ").strip()
    if choice == "3":
        print((ROOT / "START-HERE.md").read_text(encoding="utf-8").split("## Windows bridge")[0])
        return
    if choice not in ("1", "2", "4"):
        return
    if choice != "4":
        host = lan_address(input("Clock IPv4 address (no http://): ").strip())
        state = json.loads(request(host, "/status"))
        if state.get("target") != "chatgpt-ultra" or state.get("safe"):
            sys.exit("Expected ChatGPT Ultra outside safe mode. See START-HERE.md.")
        if choice == "2":
            image = ROOT / "ChatGPT-Ultra.bin"
            digest = next((line.split()[0] for line in (ROOT / "SHA256SUMS").read_text().splitlines()
                           if line.split()[-1:] == [image.name]), None)
            if not digest or hashlib.sha256(image.read_bytes()).hexdigest() != digest:
                sys.exit("Firmware checksum mismatch. Download and extract the release again.")
            if input("Keep power on. Type UPDATE to install v17: ") == "UPDATE":
                run("install_local_display.py", "--host", host, "--sha256", digest, "--image", str(image))
                print("Once v17 is confirmed, choose option 1 to set up this bridge.")
            return
        print("Checking the signed-in Codex account...")
        run("clock.py", "--once")
        print("Enter the code on the clock. Typing is hidden. This replaces any existing clock task.")
        run("auto_bridge.py", "--setup", "--host", host)
    subprocess.run(["schtasks.exe", "/End", "/TN", TASK], capture_output=True)
    subprocess.run(["schtasks.exe", "/Run", "/TN", TASK], check=True)
    print("Start requested. Allow a minute for readings. Keep this folder in place.")


if __name__ == "__main__":
    try:
        setup()
    except (OSError, ValueError, argparse.ArgumentTypeError, http.client.HTTPException,
            subprocess.CalledProcessError) as exc:
        sys.exit(f"Setup could not finish: {exc}")
