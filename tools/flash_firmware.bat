@echo off
setlocal
rem Flash the merged Release 1.0 image to a Cardputer ADV.
rem Cardputer ADV uses USB-JTAG; --no-stub is required.
set "VERSION=1.0"
set "ROOT=%~dp0.."
set "DEFAULT_IMAGE=%ROOT%\dist\emberos-cardputer-adv-v%VERSION%-firmware.bin"
if "%~1"=="" (
  echo usage: flash_firmware.bat COMx [merged-firmware.bin]
  echo example: flash_firmware.bat COM5
  exit /b 2
)
set "PORT=%~1"
set "IMAGE=%~2"
if "%IMAGE%"=="" set "IMAGE=%DEFAULT_IMAGE%"
if not exist "%IMAGE%" (
  echo firmware not found: %IMAGE%
  echo build it with: python -I tools\build_release.py
  exit /b 1
)
python -m esptool --chip esp32s3 -p %PORT% -b 115200 --no-stub --before default_reset --after hard_reset write_flash 0x0 "%IMAGE%"
