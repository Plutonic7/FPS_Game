@echo off
REM Host a PRESSURE test session in the movement gym. Others join with Join.bat and your IP address.
start "" "%~dp0Pressure.exe" /Game/Maps/Lvl_MovementGym?listen -windowed -ResX=1600 -ResY=900
