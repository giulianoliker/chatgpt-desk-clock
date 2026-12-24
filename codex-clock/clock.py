"""Windows Codex session events -> desk clock. Usage preview by default."""
import argparse
import getpass
import secrets
import ipaddress
import subprocess
from concurrent.futures import ThreadPoolExecutor
from usage import read_limits
import http.client
import json
from pathlib import Path
import time

ROOT = Path.home() / ".codex" / "sessions"


def request(host, path, body=None, token=""):
    conn = http.client.HTTPConnection(host, timeout=3)
    try:
        headers = {"Content-Type": "application/json"}
        if token:
            headers["X-Clock-Token"] = token
        conn.request("GET" if body is None else "POST", path,
                     None if body is None else json.dumps(body), headers)
        response = conn.getresponse()
        data = response.read(65536)
        if response.status != 200:
            raise ValueError(f"{path} returned HTTP {response.status}")
        return data
    finally:
        conn.close()


def translate(row, session):
    p = row.get("payload")
    if not isinstance(p, dict):
        return
    kind = p.get("type")
    event = {"task_started": "UserPromptSubmit", "task_complete": "Stop",
             "turn_aborted": "SessionEnd"}.get(kind)
    extra = {}
    if row.get("type") == "response_item" and kind in ("function_call", "custom_tool_call"):
        event = "PreToolUse"
        tool = {"exec_command": "Bash", "apply_patch": "Edit"}.get(p.get("name"), "Tool")
        extra = dict(tool=tool, kind={"Bash":"bash", "Edit":"edit"}.get(tool, "other"))
    if event:
        return "event", dict(session=session, project="Codex", event=event,
                             now=int(time.time()), **extra)


class Watcher:
    def __init__(self):
        self.offsets = {}
        self.sessions = {}

    def poll(self, root, initial=False):
        files = sorted(root.glob("*/*/*/rollout-*.jsonl"), key=lambda f: f.stat().st_mtime)
        for file in files[-20:]:
            session = self.sessions.setdefault(file, secrets.token_hex(6))
            with file.open("rb") as stream:
                if initial:
                    self.offsets[file] = stream.seek(0, 2)
                    continue
                stream.seek(self.offsets.get(file, 0))
                for line in stream:
                    if not line.endswith(b"\n"):
                        break
                    self.offsets[file] = stream.tell()
                    if not any(x in line for x in (b'"event_msg"', b'"response_item"')):
                        continue
                    try:
                        row = json.loads(line)
                    except ValueError:
                        continue
                    result = translate(row, session)
                    if not result:
                        continue
                    yield result


def display_limits(body, stamp):
    # Firmware thresholds and warnings use percent consumed.
    return (f"5-hour limit: {100 - body['h5']['pct']}% remaining | "
            f"Weekly limit: {100 - body['d7']['pct']}% remaining | "
            f"Sample: {stamp}")


def lan_address(value):
    ip = ipaddress.IPv4Address(value)
    networks = ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")
    if not any(ip in ipaddress.ip_network(net) for net in networks):
        raise argparse.ArgumentTypeError("Use the clock's private LAN IPv4 address")
    return str(ip)


def pair(host):
    status = json.loads(request(host, "/status"))
    if not isinstance(status, dict):
        raise ValueError("Unexpected clock status")
    request(host, "/api/pair/start", {})
    code = getpass.getpass("Code shown on clock: ").strip()
    token = json.loads(request(host, "/api/pair", {"code": code}))["token"]
    if not isinstance(token, str) or not token or not token.isprintable():
        raise ValueError("Invalid pairing response")
    return token


def monitor(args):
    token = pair(args.host) if args.live else None
    watcher = Watcher() if args.activity else None
    if watcher:
        list(watcher.poll(ROOT, initial=True))
    pending = {}
    refresh = retry = 0
    future = None
    with ThreadPoolExecutor(max_workers=1) as worker:
        while True:
            if future is None and time.monotonic() >= refresh:
                future = worker.submit(read_limits)
            if future and future.done():
                try:
                    limits = future.result()
                    print(display_limits(limits, time.strftime("%H:%M:%S")), flush=True)
                    # Refresh unchanged values too, so the firmware sees a heartbeat.
                    pending["limits"] = ("limits", limits)
                except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError):
                    print("Account unavailable. Retrying in one minute.", flush=True)
                    pending.pop("limits", None)
                future = None
                refresh = time.monotonic() + 60
            if watcher:
                for path, body in watcher.poll(ROOT):
                    pending[body["session"]] = (path, body)
            if time.monotonic() >= retry:
                for key, (path, body) in list(pending.items()):
                    try:
                        if token:
                            request(args.host, "/api/" + path, body, token)
                        if path == "event":
                            print(body["event"], flush=True)
                        del pending[key]
                    except (OSError, ValueError, http.client.HTTPException):
                        print("Clock unavailable. Retrying in ten seconds.", flush=True)
                        retry = time.monotonic() + 10
                        break
            time.sleep(1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--account", action="store_true", help="Read account usage (default)")
    parser.add_argument("--once", action="store_true", help="Print one reading and exit")
    parser.add_argument("--live", action="store_true", help="Pair and send to clock")
    parser.add_argument("--host", type=lan_address, help="Clock LAN IPv4 address")
    parser.add_argument("--activity", action="store_true", help="Read local Codex session events")
    args = parser.parse_args()
    if args.once:
        if args.live or args.activity:
            parser.error("--once is a usage preview only")
        print(display_limits(read_limits(), time.strftime("%H:%M:%S")))
        return
    if args.live and not args.host:
        parser.error("--live requires --host")
    monitor(args)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError,
            http.client.HTTPException) as error:
        raise SystemExit(f"Check desktop sign-in and clock connectivity ({type(error).__name__})")
