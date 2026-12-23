@echo off
rem refresh_data.cmd -- rebuild the stage editor's data file (stage_bundle.js) from the current assets/data.
rem serve.cmd does this by itself; this is for opening the HTML files without the server.
cd /d "%~dp0"
python make_bundle.py
pause
