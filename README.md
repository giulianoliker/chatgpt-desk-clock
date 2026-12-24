# ChatGPT Desk Clock

See your ChatGPT account’s **Codex five-hour and weekly usage** on a small ESP8266 weather clock. The Windows bridge reads the limits through the installed OpenAI desktop app server. It needs Python 3.10+ and a signed-in desktop app with Codex support. No Claude account or API key is required.

This is an unofficial fork of [Claude Code Desk Clock by BolgarMaxym97](https://github.com/BolgarMaxym97/claude-code-desk-clock). The original project provides the firmware, hardware documentation, animations, pairing protocol and Go host. This fork adds a separate [Windows bridge](codex-clock/) for ChatGPT. The original firmware and its labels are unchanged.

## Try it on Windows

From the repository root in PowerShell, run

```powershell
cd codex-clock
python clock.py --once
```

Compare both remaining percentages with the desktop usage indicator. These are Codex plan limits. They do not measure every ChatGPT conversation or API spending. Run `python clock.py` for a fresh reading about once a minute. Press Ctrl+C to stop.

## GeekMagic SmallTV-Ultra with stock firmware

A 240 × 240 JPEG usage card has been displayed on Ultra-V9.0.54 with the factory firmware. No firmware installation or Claude account is needed. From the codex-clock folder in Windows PowerShell, run

```powershell
$clock = Read-Host "Clock LAN IPv4 address"
python ultra.py --host $clock --watch
```

This switches to Photo Album. Reserve gptusage0.jpg and gptusage1.jpg for the bridge. It alternates between those names, checks every minute and uploads only when a percentage changes. The timestamp shows the last image update. Omit --watch for a single upload. Ctrl+C stops polling. Automatic file replacement still needs hardware verification.

Use a trusted LAN. The stock clock receives the percentages and update time as a picture over plain HTTP. Anyone with album access can see those readings. No activity events are sent in this mode.

## Other clocks with the upstream firmware

Check [hardware compatibility](docs/HARDWARE.md) first. The stock weather firmware lacks the required API. Follow the [original firmware setup](https://github.com/BolgarMaxym97/claude-code-desk-clock#readme) through Wi-Fi configuration. Skip the Claude host installation. With the clock on a trusted LAN, run this from the same folder.

```powershell
$clock = Read-Host "Clock LAN IPv4 address"
python clock.py --live --host $clock
```

Type the code displayed on the device into the terminal. The bridge keeps the pairing token in memory until exit. It sends percentages **used** and reset times to the firmware so its warning thresholds work. The terminal shows percentages **remaining**. Add `--activity` to forward basic local task events.

**Status** — Account reading has worked on Windows. Automated tests cover the conversion and simulated delivery. Pairing with the upstream firmware still needs hardware verification. See [setup, privacy and troubleshooting](codex-clock/README.md).

## Development and credits

Run `python -m unittest discover -s codex-clock` from the root. See [firmware development and HTTP API](docs/DEVELOPMENT.md). The inherited Go host, installers and [Ukrainian guide](README.uk.md) target Claude Code.

[MIT license](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md). This project is independent of OpenAI and Anthropic.
