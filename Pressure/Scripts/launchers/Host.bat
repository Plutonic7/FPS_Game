@echo off
REM Host a PRESSURE test session on the Vesper Reactor map. Others join with Join.bat and your IP address.
REM Windows Firewall will ask the first time: allow it (the game uses UDP port 7777).
start "" "%~dp0Pressure.exe" /Game/Maps/Lvl_VesperReactor?listen -windowed -ResX=1600 -ResY=900
