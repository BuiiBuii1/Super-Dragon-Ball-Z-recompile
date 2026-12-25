@echo off
rem Super Dragon Ball Z at its original speed, drawn by the PCSX2-based graphics program
cd /d "%~dp0"
set "PS2_NO_RETIME=1"
set "PS2_GS_BACKEND=gsdx"
set "PS2_GS_BACKEND_BIN=%~dp0build\native-sdbz\gsdx\pcsx2-gsrunner.exe"
rem written by scripts\port_win.py
set /p ISO=<iso_path.txt
build\native-sdbz\ps2run.exe games\sdbz\disc\SLUS_214.42 --disc "%ISO%" --ntsc --window --memcard games\sdbz\memcard.ps2 --memcard2 games\sdbz\memcard2.ps2 > games\sdbz\last_run.log 2>&1
