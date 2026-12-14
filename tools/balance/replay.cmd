@echo off
rem replay.cmd [folder] -- the auto-play runs played back in the game (docs/gameplay/34 sections 6.2 and 6.5).
rem   replay.cmd                     the list of runs in log\autoplay: double-click one to play it, at the speed chosen
rem   replay.cmd D:\runs             the list of runs in another folder
rem   replay.cmd log\autoplay\<run>  that run, at once
rem The bar at the bottom: play / pause, the speed, a timeline to drag (Space, Left / Right floors, + / - speed).
rem Its saves go to log\autoplay\replay_save, never the player's. Build first (tools\build.cmd).
setlocal
set "ROOT=%~dp0..\.."
set "EXE="
for %%P in (windows-release windows-relwithdebinfo windows-debug) do if not defined EXE if exist "%ROOT%\Build\%%P\bin\toms_game.exe" set "EXE=%ROOT%\Build\%%P\bin\toms_game.exe"
if not defined EXE (echo replay: no toms_game.exe under Build\ ^(build it first: tools\build.cmd^) & pause & exit /b 1)
if not exist "%ROOT%\log\autoplay\replay_save" mkdir "%ROOT%\log\autoplay\replay_save"
set "TOMS_SAVE_DIR=%ROOT%\log\autoplay\replay_save"
cd /d "%ROOT%"
if "%~1"=="" (start "" "%EXE%" --replay) else (start "" "%EXE%" "--replay=%~f1")
exit /b 0
