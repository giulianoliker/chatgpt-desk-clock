"""Read-only check for this custom clock update."""
import json
import sys
import http.client
from pathlib import Path
from ipaddress import IPv4Address

host=str(IPv4Address(sys.argv[1]))
connection=http.client.HTTPConnection(host,timeout=8)
try:
    connection.request("GET","/status")
    response=connection.getresponse()
    if response.status != 200: raise SystemExit(f"/status HTTP {response.status}")
    state=json.loads(response.read(65536))
finally:
    connection.close()
root=Path(__file__).resolve().parent.parent/"dist"
candidates=sorted(root.glob("build-51518941810-*/ChatGPT-Ultra.bin"))
if not candidates: raise SystemExit("Verified firmware missing. Run dist/prepare-display.ps1 first.")
app=candidates[-1].read_bytes()
if state.get("target") != "chatgpt-ultra": raise SystemExit("Wrong target")
print("Clock:",state.get("target"),"firmware",state.get("fw"),"display",state.get("display"))
print("Safe mode:",state.get("safe"),"free sketch:",state.get("freeSketch"))
print("Filesystem:",state.get("fs"),"settings:",state.get("settings"))
if state.get("safe"): raise SystemExit("STOP: safe mode")
if state.get("fw") != "dev": raise SystemExit("STOP: unexpected current firmware")
if state.get("display") == "minimal-v1": raise SystemExit("Minimal display is already installed")
if state.get("freeSketch",0) < ((len(app)+4095)//4096)*4096+4096: raise SystemExit("STOP: insufficient OTA space")
print("Ready for the paired updater. No files were sent to the clock.")
