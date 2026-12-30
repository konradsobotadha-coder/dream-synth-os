@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (python START.py) else (py -3 START.py)
pause
