@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\open_unreal.ps1" %*
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" (
 echo Build or launch failed. See unreal\MGRemaster\Saved\Logs and the error above.
 pause
)
exit /b %RESULT%
