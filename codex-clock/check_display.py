"""Read-only check for this custom clock update."""
import hashlib
import json
import sys
from check_clock import read, verify
from ipaddress import IPv4Address

host=str(IPv4Address(sys.argv[1]))
state=json.loads(read(host,"/status"))
image=bytes.fromhex("") if False else None
root=__import__("pathlib").Path(__file__).parent/"build-51513776229-83b9c0b1"
app=(root/"ChatGPT-Ultra.bin").read_bytes()
if state.get("target") != "chatgpt-ultra": raise SystemExit("Wrong target")
print("Clock:",state.get("target"),"firmware",state.get("fw"),"display",state.get("display"))
print("Safe mode:",state.get("safe"),"free sketch:",state.get("freeSketch"))
print("Filesystem:",state.get("fs"),"settings:",state.get("settings"))
if state.get("safe"): raise SystemExit("STOP: safe mode")
if state.get("fw") != "dev": raise SystemExit("STOP: unexpected current firmware")
if state.get("display") == "minimal-v1": raise SystemExit("Minimal display is already installed")
if state.get("freeSketch",0) < ((len(app)+4095)//4096)*4096+4096: raise SystemExit("STOP: insufficient OTA space")
print("Ready for the paired updater. No files were sent to the clock.")
