@echo off
rem serve.cmd -- refresh the stage editor's data from assets/data, serve the TOMS folder on http://localhost:8000
rem and open the HTML stage editor. Events are edited in the native editor (Editor\StageEventEditor.cmd).
rem Over http://localhost, Chrome and Edge allow "Open project folder", so the stage editor's Save writes straight into assets/data.
cd /d "%~dp0"
echo Refreshing the stage editor's data from assets/data ...
python make_bundle.py || goto :fail
cd /d "%~dp0..\.."
start "" "http://localhost:8000/tools/web_editors/stage_editor.html"
python -m http.server 8000
goto :eof
:fail
echo.
echo Could not refresh the data (see the error above). Is Python 3 installed and on PATH?
pause
