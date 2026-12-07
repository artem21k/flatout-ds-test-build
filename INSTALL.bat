@echo off
chcp 65001 >nul
set /p REPO=Path to FlatOut DS repository folder: 
py -3 "%~dp0install.py" "%REPO%"
if errorlevel 1 echo Installation failed. Check the error above.
pause
