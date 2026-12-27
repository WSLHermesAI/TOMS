@echo off
rem CinematicEditor.cmd -- the story's cinematics (camera, people, words, effects on a time line) beside the running game
rem (docs\gameplay\48_CINEMATIC_STORY.md). The newest build in this repo is taken first: bin\ may hold an older copy.
set "EXE=%~dp0..\Build\windows-release\bin\cinematic_editor.exe"
if not exist "%EXE%" set "EXE=%~dp0bin\cinematic_editor.exe"
if not exist "%EXE%" (
  echo The cinematic editor is not built yet. Building it now, this takes some minutes...
  call "%~dp0..\tools\build.cmd" windows-release
  set "EXE=%~dp0..\Build\windows-release\bin\cinematic_editor.exe"
)
if not exist "%EXE%" (
  echo It could not be built. The reason is above.
  pause
  exit /b 1
)
echo Starting the cinematic editor...
start "Cinematic editor" "%EXE%" %*
