@echo off
REM Join a PRESSURE test session hosted with Host.bat.
set /p HOSTIP=Host IP address:
start "" "%~dp0Pressure.exe" %HOSTIP% -windowed -ResX=1600 -ResY=900
