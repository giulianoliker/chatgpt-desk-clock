@echo off
setlocal
pushd "%~dp0"
where py.exe >nul 2>&1
if errorlevel 1 (
  python codex-clock\setup_windows.py
) else (
  py -3 codex-clock\setup_windows.py
)
if errorlevel 1 echo Setup stopped. Check the message above and START-HERE.md.
popd
pause
