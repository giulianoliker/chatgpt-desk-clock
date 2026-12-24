param([Parameter(Mandatory=$true)][string]$ClockIP)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
python -m platformio run -d firmware -e ultra
if ($LASTEXITCODE -ne 0) { throw 'Build failed. Upload skipped.' }
$hash = (Get-FileHash -Algorithm SHA256 firmware/.pio/build/ultra/firmware.bin).Hash
python codex-clock/install_local_display.py --sha256 $hash --host $ClockIP
if ($LASTEXITCODE -ne 0) { throw 'Update unconfirmed. Check clock before retrying.' }
