"""Install the locally built Ultra display on an existing paired-capable clock."""
import hashlib
import argparse
import http.client
import json
from pathlib import Path
import time

from clock import lan_address, pair, request
from update_display import upload

HOST = None
IMAGE = Path(__file__).resolve().parent.parent / "firmware/.pio/build/ultra/firmware.bin"
EXPECTED = "da545a5d2b5f938bb5b5031b09c146da0e9565aa0e56f27ef8318a5edc7a0a63"


def status():
    state = json.loads(request(HOST, "/status"))
    if state.get("target") != "chatgpt-ultra" or state.get("safe"):
        raise ValueError("Clock is not the expected Ultra or is in safe mode")
    return state


def main():
    image = IMAGE.read_bytes()
    if hashlib.sha256(image).hexdigest() != EXPECTED:
        raise ValueError("Firmware differs from the build selected for this update; stop and ask for a new check")
    state = status()
    if state.get("display") == "chatgpt-columns-v6":
        print("This display version is already installed.")
        return
    required = ((len(image) + 4095) // 4096) * 4096 + 4096
    if state.get("freeSketch", 0) < required:
        raise ValueError("Clock reports insufficient update space")
    print("Clock and firmware checked. Enter the code shown on the clock.", flush=True)
    token = pair(HOST)
    state = status()
    if state.get("freeSketch", 0) < required:
        raise ValueError("Clock reports insufficient update space")
    print("Uploading firmware. Keep the clock powered on.", flush=True)
    try:
        upload(HOST, image, token)
    except (OSError, http.client.HTTPException):
        print("Connection closed during update; checking for restart without uploading again.", flush=True)
    for _ in range(40):
        time.sleep(3)
        try:
            current = status()
            if current.get("display") == "chatgpt-columns-v6":
                print("Update verified. Allow a minute for usage readings to arrive.")
                return
        except (OSError, ValueError, http.client.HTTPException):
            continue
    print("Update could not be confirmed. Check the clock screen and network; do not repeat the upload yet.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", type=lan_address, required=True)
    HOST = parser.parse_args().host
    try:
        main()
    except (OSError, ValueError, http.client.HTTPException) as error:
        raise SystemExit(str(error))
