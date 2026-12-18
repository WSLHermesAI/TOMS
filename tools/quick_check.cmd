@echo off
rem quick_check.cmd [check .json ...] [--watch] -- auto-play quick checks (docs/gameplay/34 §3.7): a new game played by
rem itself until each check's target is reached. Offscreen and silent by default; --watch: on screen (Pause key, F7 panel).
rem No check named: every tests\sim\quick_checks\*.json. Results in log\quick_check\<name>\ (result.json, run.txt).
setlocal
cd /d "%~dp0.."
if not exist Build\windows-release\bin\toms_game.exe (echo [quick_check] no game built: run tools\build.cmd first & pause & exit /b 2)
python tests\sim\autoplay_target.py Build\windows-release\bin\toms_game.exe log\quick_check %*
set RC=%ERRORLEVEL%
if "%RC%"=="0" (echo [quick_check] every target reached) else (echo [quick_check] some did not reach their target: see log\quick_check)
if "%TOMS_NO_PAUSE%"=="" pause
exit /b %RC%
