# Windows bridge

**Recommended:** Follow [START-HERE.md](../START-HERE.md). Double-click Setup-Clock.cmd in the extracted release and choose 1 to pair and enable sign-in startup. Use 4 to restart. The commands below are the manual alternative.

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

Live mode and the scheduled bridge contact the clock. Pairing and updates use plain HTTP. Use a trusted private network and never expose the device to the internet. The clock receives pairing data, usage percentages and reset timestamps. Manual live mode keeps its token in memory. Scheduled mode saves a Windows-protected token. Desktop software may maintain its own local state.

Optional activity mode reads new entries from the 20 most recently modified local Codex session logs under `~/.codex/sessions`. It maps task starts, tool calls, completions and cancellations to firmware events. Each event uses a random session identifier, a fixed project label, a timestamp and, where applicable, a generic tool category. Prompts, file paths, tool arguments and replies stay off the clock. Rapid events may be combined. Sessions without local logs are invisible.

## Troubleshooting

- If account reading fails, open the desktop app, check the active account and confirm it shows both usage windows. The bundled interface can change with desktop updates.
- If pairing fails, check the clock's /status page, firmware and LAN address. Restart the bridge to obtain a new pairing code. Do not share pairing codes, tokens or account logs in issues.
- Keep the terminal open for manual live mode only.

## Windows sign-in startup

For a local Ultra, run `python auto_bridge.py --setup --host CLOCK_IP` once in this folder, replacing `CLOCK_IP` with its private IPv4 address, and enter the code on the clock. Setup protects the pairing token with Windows DPAPI for the signed-in user in `%LOCALAPPDATA%\ChatGPTDeskClock\pairing.bin`, saves the address in the same folder, and creates a `ChatGPT Desk Clock Bridge` Task Scheduler task. Stop any manually started bridge, then run `schtasks /Run /TN "ChatGPT Desk Clock Bridge"` to start the task immediately. It will also run at Windows sign-in.

With v17 the scheduled bridge sends an authenticated heartbeat about every 30 seconds, separately from usage readings. The clock's Weather delay is independent of the Windows retry limit. If the clock is unreachable for five minutes, the task stops and requests a Windows notification. Choose **Reconnect** once the device is online, or run `schtasks /Run /TN "ChatGPT Desk Clock Bridge"`. The notification action registers a per-user URL handler for this task. Windows notification settings may suppress it. If pairing changes, repeat setup. Account read failures are retried about once a minute.
