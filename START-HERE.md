# ChatGPT Desk Clock | SmallTV-Ultra v17

Download **ChatGPT-Desk-Clock-v17.zip** from [GitHub Releases](https://github.com/giulianoliker/chatgpt-desk-clock/releases). Choose **Extract All** and keep the folder somewhere permanent, such as Documents. GitHub's automatic source archives do not contain the firmware.

You'll need a Windows PC with [Python 3.10 or newer](https://www.python.org/downloads/windows/) including pythonw and the Python launcher, and the signed-in Codex desktop app. No PlatformIO, GitHub CLI or extra Python packages are needed. Use a trusted LAN. The PC can use Ethernet. A Wi-Fi phone or laptop is needed for first installation.

**Already using ChatGPT firmware?** Skip factory installation. For an older custom Ultra, open **Setup-Clock.cmd**, choose **2**, enter the clock IP, type UPDATE and follow the pairing prompt. Check that /status reports chatgpt-faces-v17 after reboot. If already on v17, go directly to option **1**.

## Factory installation

Only proceed on a **4 MB GeekMagic SmallTV-Ultra** with factory firmware **Ultra-V9.0.54**. This replaces the original software and photo album. A failed flash may require serial recovery. Do not use on other models. Keep power connected throughout.

1. On your home network open http://CLOCK_IP/v.json, replacing CLOCK_IP with the address on the device. Verify the model and version above. Stop if unsure.
2. Copy both extracted .bin files to your Wi-Fi phone or laptop before switching networks. On the factory clock's http://CLOCK_IP/update page upload **Ultra-Install.bin** first. Wait for the screen to show ChatGPT-Install.
3. Join **ChatGPT-Install** using the displayed password. Stay connected despite the no-internet warning. Open the HTTP address shown on the clock, normally http://192.168.4.1/. Select **ChatGPT-Ultra.bin** from the same ZIP and choose Install firmware. The installer checks that the two files match.
4. After restart join **ChatGPT-Clock** using the new displayed password. Follow the screen to select your 2.4 GHz Wi-Fi and enter its password. Rejoin your usual network. Find the clock's new IPv4 address in your router's connected devices. Reserve it so it stays the same.
5. Open http://CLOCK_IP/status using the new address. Confirm chatgpt-faces-v17. If an upload loses connection, check the screen before retrying. Never repeat the factory step on a custom clock.

## Windows bridge

1. Open Codex on Windows, sign in and check that both five-hour and weekly limits are available. Stop any manual clock.py session with Ctrl+C.
2. Double-click **Setup-Clock.cmd** in the extracted folder. Choose **1**. Enter the clock's IPv4 address without http://. The launcher checks account access, then the clock displays a pairing code. Type it in the terminal and press Enter. The characters are hidden.
3. Windows Task Scheduler starts **ChatGPT Desk Clock Bridge** now and at sign-in. You can close the window. Keep the folder in place. Repeat option 1 if the clock address or folder changes. This replaces the previous task.
4. Allow a minute. Open http://CLOCK_IP/status and check that bridge is true. Open http://CLOCK_IP/ to pair the browser separately and choose Classic, Arcade or Weather. The Weather face stays visible if explicitly selected.

The bridge sends a heartbeat about every 30 seconds and reads allowances about once a minute. If the clock is unreachable for five minutes, the task stops. Choose **Reconnect** in the Windows notification or use option **4** after the clock is online. If the task is missing, repeat option 1. If Python is missing, install Python with its launcher and reopen the folder. If task creation is denied, check Task Scheduler permissions for your signed-in user.

To remove automatic startup, end and delete the named task in Task Scheduler. Pairing data lives in %LOCALAPPDATA%\ChatGPTDeskClock. Keep pairing codes and keys private. Local communication and optional OpenWeather requests use HTTP. Never forward the clock's port to the internet.

For command-line setup see [the bridge guide](codex-clock/README.md).
