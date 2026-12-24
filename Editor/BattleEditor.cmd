@echo off
rem BattleEditor.cmd -- monsters, weapons and test battles beside the running game, 3D as in the game
rem (docs\gameplay\13_BATTLE_EDITOR.md). The newest build in this repo is taken first: bin\ may hold an older copy.
set "EXE=%~dp0..\Build\windows-release\bin\battle_editor.exe"
if not exist "%EXE%" set "EXE=%~dp0bin\battle_editor.exe"
if not exist "%EXE%" (
  echo The battle editor is not built yet. Building it now, this takes some minutes...
  call "%~dp0..\tools\build.cmd" windows-release
  set "EXE=%~dp0..\Build\windows-release\bin\battle_editor.exe"
)
if not exist "%EXE%" (
  echo It could not be built. The reason is above.
  pause
  exit /b 1
)
echo Starting the battle editor...
start "Battle editor" "%EXE%" %*
