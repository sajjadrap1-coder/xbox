@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy RemoteSigned -File "%~dp0Prepare-Series.ps1"
if errorlevel 1 pause
