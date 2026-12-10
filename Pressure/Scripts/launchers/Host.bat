@echo off
REM Host a PRESSURE lobby in your ship; start the match at the launch table. Others join with Join.bat and your IP address.
REM Windows Firewall will ask the first time: allow it (the game uses UDP port 7777).
start "" "%~dp0Pressure.exe" /Game/Maps/Lvl_ShipHub?listen -windowed -ResX=1600 -ResY=900
