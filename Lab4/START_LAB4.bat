@echo off
cd /d "%~dp0.."
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "Lab4\tools\run_lab4.ps1"
pause
