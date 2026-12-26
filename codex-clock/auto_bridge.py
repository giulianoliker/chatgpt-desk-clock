"""One-time pairing and bounded-retry background bridge for Windows."""
import argparse
import base64
import ctypes
from ctypes import wintypes
import http.client
import json
import os
from pathlib import Path
import subprocess
import sys
import time

from clock import lan_address, pair, request
from usage import read_limits

HOST = None
TASK = "ChatGPT Desk Clock Bridge"
DATA = Path(os.environ["LOCALAPPDATA"]) / "ChatGPTDeskClock"
TOKEN = DATA / "pairing.bin"
HOST_FILE = DATA / "host.txt"
RETRY_SECONDS = 30
DEADLINE_SECONDS = 300


class Blob(ctypes.Structure):
    _fields_ = [("size", wintypes.DWORD), ("data", ctypes.POINTER(ctypes.c_ubyte))]


def protect(data, decrypt=False):
    crypt = ctypes.WinDLL("crypt32", use_last_error=True)
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.LocalFree.argtypes = [ctypes.c_void_p]
    kernel.LocalFree.restype = ctypes.c_void_p
    data_buf = (ctypes.c_ubyte * len(data)).from_buffer_copy(data)
    source = Blob(len(data), data_buf)
    target = Blob()
    if decrypt:
        fn = crypt.CryptUnprotectData
        fn.argtypes = [ctypes.POINTER(Blob), ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                       ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(Blob)]
    else:
        fn = crypt.CryptProtectData
        fn.argtypes = [ctypes.POINTER(Blob), wintypes.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p,
                       ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(Blob)]
    fn.restype = wintypes.BOOL
    if not fn(ctypes.byref(source), None, None, None, None, 1, ctypes.byref(target)):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        return ctypes.string_at(target.data, target.size)
    finally:
        kernel.LocalFree(target.data)


def notify(message):
    # A short-lived tray notification, shown in the signed-in user's desktop session.
    quoted = "'" + message.replace("'", "''") + "'"
    code = ("Add-Type -AssemblyName System.Windows.Forms; "
            "$n=New-Object System.Windows.Forms.NotifyIcon; "
            "$n.Icon=[System.Drawing.SystemIcons]::Information; $n.Visible=$true; "
            "$n.ShowBalloonTip(10000,'ChatGPT Desk Clock', " + quoted + ", "
            "[System.Windows.Forms.ToolTipIcon]::Warning); Start-Sleep -Seconds 12; $n.Dispose()")
    encoded = base64.b64encode(code.encode("utf-16le")).decode("ascii")
    try:
        subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-WindowStyle", "Hidden",
                        "-EncodedCommand", encoded], creationflags=subprocess.CREATE_NO_WINDOW, timeout=20,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
    except (OSError, subprocess.TimeoutExpired):
        pass


def notify_offline():
    # The action must outlive this process. Bind it only to the fixed task,
    # never passing URL content through to the command.
    import winreg
    scheme = "chatgpt-desk-clock-reconnect"
    app = "ChatGPTDeskClock.Bridge"
    classes = "Software\\Classes\\"
    command = subprocess.list2cmdline([str(Path(sys.executable).with_name("pythonw.exe")),
                                      str(Path(__file__).resolve()), "--reconnect"])
    try:
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, classes + scheme) as key:
            winreg.SetValueEx(key, "", 0, winreg.REG_SZ, "URL:ChatGPT Desk Clock")
            winreg.SetValueEx(key, "URL Protocol", 0, winreg.REG_SZ, "")
            with winreg.CreateKey(key, "shell\\open\\command") as action:
                winreg.SetValueEx(action, "", 0, winreg.REG_SZ, command)
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, classes + "AppUserModelId\\" + app) as key:
            winreg.SetValueEx(key, "DisplayName", 0, winreg.REG_SZ, "ChatGPT Desk Clock")
        script = f"""
$ErrorActionPreference = 'Stop'
$null = [Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType=WindowsRuntime]
$xml = [Windows.Data.Xml.Dom.XmlDocument, Windows.Data.Xml.Dom.XmlDocument, ContentType=WindowsRuntime]::new()
$xml.LoadXml('<toast activationType="protocol" launch="{scheme}:start">
<visual><binding template="ToastGeneric"><text>Clock offline</text>
<text>The bridge stopped after 5 minutes. Turn on the clock, then select Reconnect.</text>
</binding></visual><actions><action content="Reconnect" activationType="protocol"
arguments="{scheme}:start"/></actions></toast>')
$toast = [Windows.UI.Notifications.ToastNotification]::new($xml)
$toast.Tag = 'offline'
[Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('{app}').Show($toast)
"""
        subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-WindowStyle",
                        "Hidden", "-Command", script], creationflags=subprocess.CREATE_NO_WINDOW,
                       capture_output=True, timeout=15, check=True)
    except (OSError, subprocess.SubprocessError):
        notify("Clock unavailable for 5 minutes. Restart the bridge from Task Scheduler.")


def reconnect():
    # Allow the notifying task to finish before asking Windows to start it.
    time.sleep(2)
    result = subprocess.run(["schtasks.exe", "/Run", "/TN", TASK],
                            creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True)
    if result.returncode:
        notify("Could not restart the bridge. Check Task Scheduler.")


def setup():
    lan_address(HOST)
    state = json.loads(request(HOST, "/status"))
    if state.get("target") != "chatgpt-ultra":
        raise ValueError("This address is not the expected ChatGPT Ultra clock")
    token = pair(HOST)
    request(HOST, "/api/settings", token=token)
    DATA.mkdir(parents=True, exist_ok=True)
    TOKEN.write_bytes(protect(token.encode("utf-8")))
    HOST_FILE.write_text(HOST, encoding="ascii")
    pythonw = Path(sys.executable).with_name("pythonw.exe")
    if not pythonw.is_file():
        raise ValueError("pythonw.exe was not found next to Python")
    command = subprocess.list2cmdline([str(pythonw), str(Path(__file__).resolve()), "--run"])
    result = subprocess.run(["schtasks.exe", "/Create", "/TN", TASK, "/SC", "ONLOGON", "/TR", command,
                             "/F"], capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError("Could not create startup task: " + (result.stderr or result.stdout).strip())
    print("Pairing saved and startup task created. The bridge will start when you sign in.")
    print("To start it now, stop the existing bridge with Ctrl+C, then run:")
    print('schtasks /Run /TN "ChatGPT Desk Clock Bridge"')


def try_clock(token):
    # An authenticated heartbeat also works on older firmware as a no-op.
    request(HOST, "/api/limits", {"heartbeat": True}, token)


def run():
    # Avoid duplicate scheduled instances; this mutex is released automatically on exit.
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateMutexW.argtypes = [ctypes.c_void_p, wintypes.BOOL, wintypes.LPCWSTR]
    kernel.CreateMutexW.restype = wintypes.HANDLE
    mutex = kernel.CreateMutexW(None, False, "Local\\ChatGPTDeskClockBridge")
    if not mutex:
        raise ctypes.WinError(ctypes.get_last_error())
    if ctypes.get_last_error() == 183:
        return
    try:
        token = protect(TOKEN.read_bytes(), decrypt=True).decode("utf-8")
    except (OSError, UnicodeError):
        notify("Pairing could not be read. Run the desk clock setup again.")
        return
    disconnected_at = time.monotonic()
    next_check = 0.0
    next_read = 0.0
    connected = False
    while True:
        now = time.monotonic()
        if not connected and now >= next_check:
            if now - disconnected_at >= DEADLINE_SECONDS:
                notify_offline()
                return
            try:
                try_clock(token)
                connected = True
                next_read = 0
                next_check = time.monotonic() + RETRY_SECONDS
            except (OSError, ValueError, http.client.HTTPException):
                next_check = time.monotonic() + RETRY_SECONDS
        elif connected and now >= next_check:
            try:
                try_clock(token)
            except (OSError, ValueError, http.client.HTTPException):
                connected = False
                disconnected_at = time.monotonic()
            next_check = time.monotonic() + RETRY_SECONDS
        if connected and now >= next_read:
            try:
                limits = read_limits()
            except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError):
                # Account errors do not establish that the clock is offline.
                next_read = time.monotonic() + 60
            else:
                try:
                    request(HOST, "/api/limits", limits, token)
                except (OSError, ValueError, http.client.HTTPException):
                    connected = False
                    disconnected_at = time.monotonic()
                    next_check = disconnected_at + RETRY_SECONDS
                next_read = time.monotonic() + 60
        time.sleep(1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--setup", action="store_true")
    parser.add_argument("--run", action="store_true")
    parser.add_argument("--host", type=lan_address, help="Clock private IPv4 address (required for setup)")
    parser.add_argument("--reconnect", action="store_true")
    args = parser.parse_args()
    try:
        if args.reconnect:
            reconnect()
        elif args.setup:
            if not args.host:
                parser.error("--setup requires --host")
            HOST = args.host
            setup()
        elif args.run:
            HOST = lan_address(HOST_FILE.read_text(encoding="ascii").strip())
            run()
        else:
            parser.error("Choose --setup or --run")
    except (OSError, ValueError, KeyError, RuntimeError, http.client.HTTPException) as error:
        if args.run:
            notify("The bridge stopped. Run the desk clock setup again if pairing changed.")
        else:
            raise SystemExit(f"Setup failed: {error}")
