@echo off
setlocal
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0apps\android-auto-and-carplay\tools\setup\Setup-Laptop.ps1"
if errorlevel 1 pause