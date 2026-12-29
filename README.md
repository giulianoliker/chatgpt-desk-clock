# ChatGPT Desk Clock

![Three white SmallTV-Ultra clocks showing Classic, Arcade and Weather](docs/media/chatgpt-desk-clock.png)

*Classic, Arcade and Weather on the same 240 x 240 display. Illustrative render with sample readings.*

See your ChatGPT account's **Codex five-hour and weekly usage** on a small ESP8266 weather clock. The Windows bridge reads the limits through the installed OpenAI desktop app server. It needs Python 3.10+ and a signed-in desktop app with Codex support. No Claude account or API key is required.

This is an unofficial fork of [Claude Code Desk Clock by BolgarMaxym97](https://github.com/BolgarMaxym97/claude-code-desk-clock). The original project provides the firmware, hardware documentation, animations, pairing protocol and Go host. This fork adds a separate [Windows bridge](codex-clock/) for ChatGPT. The Ultra build replaces the original mascot dashboard with a dedicated usage display. The upstream clock build remains available.

## Install v17 on SmallTV-Ultra

[Download releases](https://github.com/giulianoliker/chatgpt-desk-clock/releases) | [Step-by-step installation](START-HERE.md) | [Windows bridge guide](codex-clock/README.md)

Choose **ChatGPT-Desk-Clock-v17.zip** under Assets when available. Extract it to a permanent folder. New users should read **START-HERE.md** before flashing. Already running custom Ultra firmware? Double-click **Setup-Clock.cmd** and choose **2** to upgrade, then **1** to pair and run at sign-in. On v17 go straight to **1**.

## Try it on Windows

From the repository root in PowerShell, run

```powershell
cd codex-clock
python clock.py --once
```

Compare both remaining percentages with the desktop usage indicator. These are Codex plan limits. They do not measure every ChatGPT conversation or API spending. Run `python clock.py` for a fresh reading about once a minute. Press Ctrl+C to stop.

## GeekMagic SmallTV-Ultra with stock firmware

A 240 x 240 JPEG usage card has been displayed on Ultra-V9.0.54 with the factory firmware. No firmware installation or Claude account is needed. From the codex-clock folder in Windows PowerShell, run

```powershell
$clock = Read-Host "Clock LAN IPv4 address"
python ultra.py --host $clock --watch
```

This switches to Photo Album. Reserve gptusage0.jpg and gptusage1.jpg for the bridge. It alternates between those names, checks every minute and uploads only when a percentage changes. The timestamp shows the last image update. Omit --watch for a single upload. Ctrl+C stops polling. Automatic file replacement still needs hardware verification.

Use a trusted LAN. The stock clock receives the percentages and update time as a picture over plain HTTP. Anyone with album access can see those readings. No activity events are sent in this mode.

## SmallTV-Ultra v17

Open the clock's LAN address in a browser, pair using the code on its screen and choose **Clock face** in the dark settings page.

| Face | What you see |
| --- | --- |
| Classic (default) | Five-hour and weekly percentages remaining, vertical bars and reset countdowns |
| Arcade | Oversized pixel digits and two animated characters that react independently to your allowances |
| Weather | Local time, current temperature in Celsius, animated conditions, a 24-hour outlook and the last known allowances with their age |

Classic and Arcade change colour at 50% and 20% remaining. Pick shared colours or reset each face to its defaults. Set separate day and night brightness, sleep hours, time zone and Wi-Fi in the same page.

### When the PC goes offline

The Windows background bridge sends a heartbeat roughly every 30 seconds and reads usage about once a minute. A delayed account reading alone won't trigger Weather. After **2 to 60 minutes** without bridge contact (default 5), the clock switches to Weather. Contact restores the selected face. Weather stays on if selected explicitly. On startup the clock shows Weather until the bridge checks in. Periodic snapshots can be older than the last live reading.

### Set up weather

In **Weather**, select **Enabled**, enter an OpenWeather API key, find a city or enter latitude and longitude, then save. A green check appears after a successful weather fetch. Disabling weather keeps the settings. The clock fetches current conditions every 15 minutes and estimates the next 24-hour high and low from eight forecast samples refreshed hourly. Weather needs Wi-Fi but runs independently of Windows.

**Privacy:** Use a trusted or isolated network. Local pairing, updates and OpenWeather requests use unencrypted HTTP. The weather service receives the key and location. The clock stores credentials in flash. Keep its web interface off the public internet.

### Developer upgrade from source

From the repository root on Windows with Python and PlatformIO installed, run the following. This is **only for clocks already running this fork's custom firmware**. Keep the clock powered and enter its pairing code when prompted.

```powershell
$clock = Read-Host "Clock LAN IPv4 address"
powershell -ExecutionPolicy Bypass -File .\install-v17.ps1 -ClockIP $clock
```

Update the [Windows bridge](codex-clock/README.md) too. For an existing scheduled task pointing to this checkout, restart it to load heartbeat support.

```powershell
schtasks /End /TN "ChatGPT Desk Clock Bridge"
schtasks /Run /TN "ChatGPT Desk Clock Bridge"
```

## Other clocks with the upstream firmware

Check [hardware compatibility](docs/HARDWARE.md) first. The stock weather firmware lacks the required API. Follow the [original firmware setup](https://github.com/BolgarMaxym97/claude-code-desk-clock#readme) through Wi-Fi configuration. Skip the Claude host installation. With the clock on a trusted LAN, run this from the same folder.

```powershell
$clock = Read-Host "Clock LAN IPv4 address"
python clock.py --live --host $clock
```

Type the code displayed on the device into the terminal. The bridge keeps the pairing token in memory until exit. It sends percentages **used** and reset times to the firmware so its warning thresholds work. The terminal shows percentages **remaining**. Add `--activity` to forward basic local task events.

**Status** - Account reading has worked on Windows. Automated tests cover the conversion and simulated delivery. Pairing with the upstream firmware still needs hardware verification. See [setup, privacy and troubleshooting](codex-clock/README.md).

## Development and credits

Run `python -m unittest discover -s codex-clock` from the root. See [firmware development and HTTP API](docs/DEVELOPMENT.md). The inherited Go host, installers and [Ukrainian guide](README.uk.md) target Claude Code.

[MIT license](LICENSE) � [Third-party notices](THIRD_PARTY_NOTICES.md). This project is independent of OpenAI and Anthropic.
