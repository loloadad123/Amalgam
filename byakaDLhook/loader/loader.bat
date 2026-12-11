@echo off
set "DLL=%~dp0..\bin\byakaDLhookx64Release.dll"
if not exist "%DLL%" set "DLL=%~dp0byakaDLhookx64Release.dll"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0loader.ps1" "%DLL%"
echo.
pause
