"""Upgrade an already-paired Ultra over its authenticated LAN updater."""
import argparse
import base64
import hashlib
import http.client
import json
from pathlib import Path
import secrets
import subprocess
import tempfile
import time
from clock import lan_address, pair, request

RUN = "51518941810"
DIGEST = "415353796d011d63cd4a28ff9fe2f4e018a2e14408e0cec1e0753750a011a039"


def status(host):
    data = json.loads(request(host, "/status"))
    if data.get("target") != "chatgpt-ultra":
        raise ValueError("Expected the custom ChatGPT Ultra firmware")
    return data


def verify(image, state):
    if len(image) != 709072 or hashlib.sha256(image).hexdigest() != DIGEST:
        raise ValueError("Firmware integrity check failed")
    if state.get("safe") or not state.get("fs") or not state.get("settings"):
        raise ValueError("Clock is in safe mode or settings storage is unavailable")
    if state.get("freeSketch", 0) < ((len(image)+4095)//4096)*4096 + 4096:
        raise ValueError("Insufficient update space")


def upload(host, image, token):
    boundary = secrets.token_hex(18)
    body = (f'--{boundary}\r\nContent-Disposition: form-data; name="firmware"; '
            'filename="ChatGPT-Ultra.bin"\r\nContent-Type: application/octet-stream\r\n\r\n').encode()
    body += image + f"\r\n--{boundary}--\r\n".encode()
    auth = base64.b64encode(("clock:" + token).encode()).decode()
    conn = http.client.HTTPConnection(host, timeout=120)
    try:
        conn.request("POST", "/update", body, {
            "Content-Type": "multipart/form-data; boundary=" + boundary,
            "Authorization": "Basic " + auth})
        response = conn.getresponse()
        result = response.read(8192)
        if response.status != 200 or b"update error" in result.lower():
            raise ValueError("Clock rejected the update. HTTP " + str(response.status))
    finally:
        conn.close()


def main(host):
    state = status(host)
    if state.get("display") == "minimal-v1":
        print("Minimal display is already installed.")
        return
    with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent) as folder:
        subprocess.run(["gh", "run", "download", RUN, "--repo",
                        "giulianoliker/chatgpt-desk-clock", "--name", "ChatGPT-Ultra",
                        "--dir", folder], check=True)
        image = (Path(folder) / "ChatGPT-Ultra.bin").read_bytes()
    verify(image, state)
    print("Verified minimal firmware. Enter the code on the clock here. Typing is hidden.")
    token = pair(host)
    verify(image, status(host))
    print("Installing. Leave power connected until restart.", flush=True)
    try:
        upload(host, image, token)
    except (OSError, http.client.HTTPException):
        print("Connection closed. Checking for reboot without resending.")
    for _ in range(40):
        time.sleep(3)
        try:
            state = status(host)
        except (ValueError, OSError, http.client.HTTPException):
            continue
        if state.get("display") == "minimal-v1" and not state.get("safe"):
            print("Verified minimal-v1 on clock. Allow a minute for the running bridge to refresh.")
            return
    raise SystemExit("Update unconfirmed. Do not reflash. Check the screen and IP address.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", type=lan_address)
    try:
        main(parser.parse_args().host)
    except (OSError, ValueError, http.client.HTTPException, subprocess.SubprocessError) as exc:
        raise SystemExit(str(exc))
