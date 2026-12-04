@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not defined UE_ROOT set "UE_ROOT=C:\Program Files\Epic Games\UE_5.2"
set "HF_PYTHON=%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if not exist "%HF_PYTHON%" (
  echo UE 5.2.1 bundled Python was not found.
  echo Set UE_ROOT to the Unreal Engine 5.2.1 installation folder, then retry.
  pause
  exit /b 1
)
"%HF_PYTHON%" "%~dp0package_windows.py" --engine-root "%UE_ROOT%" %*
set "HF_RESULT=%ERRORLEVEL%"
pause
exit /b %HF_RESULT%
