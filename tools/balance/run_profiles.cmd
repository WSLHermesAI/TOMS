@echo off
rem run_profiles.cmd [options] -- every auto-play profile run offscreen, then log\autoplay\report.html (docs/gameplay/34 sections 4 and 7).
rem   run_profiles.cmd                       every profile of assets\data\autoplay.json, seed 1
rem   run_profiles.cmd --seeds 1-5           five seeds each
rem   run_profiles.cmd --profiles average_70 --stop-at F20
rem Build first (tools\build.cmd). Double-click: it waits for a key at the end, so its lines stay on screen.
setlocal
set "ROOT=%~dp0..\.."
where python >nul 2>nul || (echo run_profiles: Python is not on PATH & pause & exit /b 1)
python "%ROOT%\tools\balance\run_profiles.py" %*
set "RC=%ERRORLEVEL%"
if "%~1"=="" pause
exit /b %RC%
