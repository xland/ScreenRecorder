@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0record.ps1" %*
exit /b %ERRORLEVEL%
