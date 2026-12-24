# Windows bridge

Use Python 3.10 or later. No pip packages are needed. Run commands here from the codex-clock folder.

| Command | Behaviour |
| --- | --- |
| `python clock.py --account --once` | Print a single account reading and exit. The account flag is optional. |
| `python clock.py` | Poll the desktop app server about once a minute. |
| `python clock.py --live --host $clock` | Pair and refresh both gauges. Set $clock to the device's private IPv4 address in PowerShell first. |
| `python clock.py --activity` | Preview task events alongside account readings. Can also be combined with live mode. |
| `python -m unittest -v` | Run offline tests using synthetic data. |

## Data flow

The bridge starts the installed OpenAI.Codex package's app server and requests `account/rateLimits/read` over standard input and output. The server handles sign-in. The bridge selects the Codex limits, validates the 300-minute and 10,080-minute windows, and discards other account fields. If a reading fails, it skips that update. The display may retain a previous reading.

Only live mode contacts the clock. Pairing and updates use plain HTTP. Use a trusted private network and never expose the device to the internet. The clock receives pairing data, usage percentages and reset timestamps. The bridge does not write credentials or usage history to disk. Desktop software may maintain its own local state.

Optional activity mode reads new entries from the 20 most recently modified local Codex session logs under `~/.codex/sessions`. It maps task starts, tool calls, completions and cancellations to firmware events. Each event uses a random session identifier, a fixed project label, a timestamp and, where applicable, a generic tool category. Prompts, file paths, tool arguments and replies stay off the clock. Rapid events may be combined. Sessions without local logs are invisible.

## Troubleshooting

- If account reading fails, open the desktop app, check the active account and confirm it shows both usage windows. The bundled interface can change with desktop updates.
- If pairing fails, check the clock's /status page, firmware and LAN address. Restart the bridge to obtain a new pairing code. Do not share pairing codes, tokens or account logs in issues.
- Keep the terminal open during use. The bridge installs no background service.

## Windows sign-in startup

For a local Ultra, run `python auto_bridge.py --setup --host CLOCK_IP` once in this folder, replacing `CLOCK_IP` with its private IPv4 address, and enter the code on the clock. Setup protects the pairing token with Windows DPAPI for the signed-in user in `%LOCALAPPDATA%\ChatGPTDeskClock\pairing.bin`, saves the address in the same folder, and creates a `ChatGPT Desk Clock Bridge` Task Scheduler task. Stop any manually started bridge, then run `schtasks /Run /TN "ChatGPT Desk Clock Bridge"` to start the task immediately. It will also run at Windows sign-in.

The background task checks the clock every 30 seconds while disconnected, stopping after 5 minutes with a Windows notification. To retry manually, run `schtasks /Run /TN "ChatGPT Desk Clock Bridge"`. If the clock's pairing changes, repeat setup. Account-reading errors are retried once a minute and do not imply the clock is offline. The task uses the private LAN and the device API's existing HTTP pairing protocol.
