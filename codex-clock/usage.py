"""Read usage via the installed OpenAI app server. Never read auth files."""
import json
import os
from pathlib import Path
import subprocess
import queue
import threading
import time

# Prevent console windows flashing when the bridge runs via pythonw at sign-in.
NO_WINDOW = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0


def executable():
    resources = os.getenv("CODEX_ELECTRON_RESOURCES_PATH")
    if resources and (Path(resources) / "codex.exe").is_file():
        return str(Path(resources) / "codex.exe")
    location = subprocess.check_output([
        "powershell.exe", "-NoProfile", "-Command",
        "(Get-AppxPackage -Name OpenAI.Codex).InstallLocation"
    ], text=True, timeout=10, creationflags=NO_WINDOW).strip()
    if not location:
        raise ValueError("OpenAI.Codex package unavailable")
    return str(Path(location) / "app" / "resources" / "codex.exe")


def gauges(result):
    limits = (result.get("rateLimitsByLimitId") or {}).get("codex") or result["rateLimits"]
    if limits.get("limitId") not in (None, "codex"):
        raise ValueError("Unexpected usage category")
    output = {}
    for key in ("primary", "secondary"):
        w = limits.get(key) or {}
        name = {300: "h5", 10080: "d7"}.get(w.get("windowDurationMins"))
        pct = w.get("usedPercent")
        if name and isinstance(pct, (int, float)) and 0 <= pct <= 100 and (w.get("resetsAt") or 0) > time.time():
            output[name] = dict(pct=round(pct), resets_at=w["resetsAt"])
    if len(output) != 2:
        raise ValueError("No current five-hour and weekly limits")
    return output


def read_limits():
    with subprocess.Popen([executable(), "app-server"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                          text=True, encoding="utf8", creationflags=NO_WINDOW) as proc:
        inbox = queue.Queue()

        def receive():
            for line in proc.stdout:
                inbox.put(line)
            inbox.put(None)

        threading.Thread(target=receive, daemon=True).start()

        def send(method, params, number=None):
            msg = dict(method=method, params=params)
            if number is not None:
                msg["id"] = number
            print(json.dumps(msg), file=proc.stdin, flush=True)
            if number is None:
                return
            deadline = time.monotonic() + 15
            while True:
                try:
                    line = inbox.get(timeout=max(0, deadline - time.monotonic()))
                except queue.Empty:
                    raise TimeoutError(method + " timed out") from None
                if not line:
                    raise ValueError("App server stopped during " + method)
                reply = json.loads(line)
                if reply.get("id") == number:
                    if "error" in reply:
                        raise ValueError(f"{method} failed (RPC {reply['error'].get('code')})")
                    return reply["result"]

        try:
            send("initialize", {"clientInfo": {"name": "desk_clock", "version": "0.1"}}, 1)
            send("initialized", {})
            return gauges(send("account/rateLimits/read", {"excludeResetCreditDetails": True}, 2))
        finally:
            proc.stdin.close()
            try:
                proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                proc.kill()
