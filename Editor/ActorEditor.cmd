@echo off
rem ActorEditor.cmd -- the 3D fighters: the weapon in the hand, the arrow, each clip's effects, sounds and blow
rem (assets\data\actors3d.json; docs\engine\29_3D_HERO.md). The newest build in this repo is taken first.
set "EXE=%~dp0..\Build\windows-release\bin\actor_editor.exe"
if not exist "%EXE%" set "EXE=%~dp0bin\actor_editor.exe"
if not exist "%EXE%" (
  echo The actor editor is not built yet. Building it now, this takes some minutes...
  call "%~dp0..\tools\build.cmd" windows-release
  set "EXE=%~dp0..\Build\windows-release\bin\actor_editor.exe"
)
if not exist "%EXE%" (
  echo It could not be built. The reason is above.
  pause
  exit /b 1
)
echo Starting the actor editor...
start "Actor editor" "%EXE%" %*
