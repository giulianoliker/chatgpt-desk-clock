"""Stock SmallTV-Ultra usage card. No firmware update."""
import argparse
import base64
import http.client
import json
import secrets
import subprocess
import time
from clock import lan_address
from usage import read_limits


def render(limits):
    values = [100 - limits[k]["pct"] for k in ("h5", "d7")]
    script = "$short,$week=" + ",".join(map(str, values)) + "\n" + r"""
Add-Type -AssemblyName System.Drawing
$img = [Drawing.Bitmap]::new(240,240)
$g = [Drawing.Graphics]::FromImage($img)
$g.Clear([Drawing.Color]::FromArgb(13,18,32))
$g.TextRenderingHint = 'AntiAliasGridFit'
function Paint-Label($s,$x,$y,$size,$color) {
    $font = [Drawing.Font]::new('Segoe UI',[single]$size,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $g.DrawString([string]$s,$font,$color,[single]$x,[single]$y)
    $font.Dispose()
}
$white = [Drawing.Brushes]::White
$muted = [Drawing.Brushes]::LightSteelBlue
Paint-Label 'ChatGPT' 13 9 19 $white
Paint-Label 'REMAINING' 149 17 12 $muted
function Paint-Gauge($label,$amount,$y,$brush) {
    Paint-Label $label 14 ($y+14) 17 $muted
    Paint-Label "$amount%" 112 $y 36 $white
    $g.FillRectangle([Drawing.Brushes]::Black,17,($y+51),206,8)
    $g.FillRectangle($brush,17,($y+51),[int](2.06*$amount),8)
}
Paint-Gauge '5-hour' $short 43 ([Drawing.Brushes]::DeepSkyBlue)
Paint-Gauge 'Weekly' $week 124 ([Drawing.Brushes]::MediumPurple)
Paint-Label ('Updated  ' + (Get-Date -Format 'HH:mm')) 14 205 14 $muted
$stream = [IO.MemoryStream]::new()
$img.Save($stream,[Drawing.Imaging.ImageFormat]::Jpeg)
[Convert]::ToBase64String($stream.ToArray())
$g.Dispose()
$img.Dispose()
$stream.Dispose()
"""
    encoded = base64.b64encode(script.encode("utf-16le")).decode()
    data = subprocess.check_output(["powershell.exe", "-NoProfile", "-NonInteractive",
                                    "-EncodedCommand", encoded], timeout=20)
    image = base64.b64decode(data.strip(), validate=True)
    if not image.startswith(b"\xff\xd8") or not image.endswith(b"\xff\xd9"):
        raise ValueError("Invalid JPEG")
    return image


def send(host, path, body=None, headers=None):
    conn = http.client.HTTPConnection(host, timeout=10)
    try:
        conn.request("GET" if body is None else "POST", path, body, headers or {})
        response = conn.getresponse()
        data = response.read(65536)
        if response.status not in (200, 201, 204, 302, 303):
            raise ValueError(f"{path} returned HTTP {response.status}")
        return data
    finally:
        conn.close()


def display(host, image, slot):
    info = json.loads(send(host, "/v.json"))
    if info.get("m") != "SmallTV-Ultra":
        raise ValueError("Expected SmallTV-Ultra. No upload attempted.")
    name = f"gptusage{slot}.jpg"
    boundary = secrets.token_hex(16)
    body = (f'--{boundary}\r\nContent-Disposition: form-data; name="file"; filename="{name}"\r\n'
            'Content-Type: image/jpeg\r\n\r\n').encode() + image + f"\r\n--{boundary}--\r\n".encode()
    send(host, "/doUpload?dir=/image/", body,
         {"Content-Type": "multipart/form-data; boundary=" + boundary})
    time.sleep(1)
    send(host, "/set?img=/image/" + name)
    send(host, "/set?theme=3")
    print("Requested photo album display:", name)


def monitor(host, watch):
    previous = None
    slot = 0
    while True:
        try:
            limits = read_limits()
            remaining = tuple(100 - limits[k]["pct"] for k in ("h5", "d7"))
            print(time.strftime("%H:%M:%S"), "Remaining: %d%% five-hour, %d%% weekly" % remaining, flush=True)
            if remaining != previous:
                display(host, render(limits), slot)
                previous = remaining
                slot = 1 - slot
        except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError,
                http.client.HTTPException) as error:
            if not watch:
                raise
            print(f"Refresh failed ({type(error).__name__}). Retrying in 60 seconds.", flush=True)
        if not watch:
            return
        time.sleep(60)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", type=lan_address, required=True)
    parser.add_argument("--watch", action="store_true", help="Check every minute and upload changes")
    args = parser.parse_args()
    try:
        monitor(args.host, args.watch)
    except KeyboardInterrupt:
        pass
