@echo off
rem GltfViewer.cmd -- view .gltf / .glb models (drop a file on this launcher to open it) (Editor\README.md)
rem The newest build in this repo is taken first, else the copy in Editor\bin.
set "EXE=%~dp0..\Build\windows-release\bin\gltf_viewer.exe"
if not exist "%EXE%" set "EXE=%~dp0bin\gltf_viewer.exe"
start "" "%EXE%" %*
