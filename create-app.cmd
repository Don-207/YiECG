@echo off
rem File: create-app.cmd
rem Function: Create a thin board-independent application in YiECG.
rem Author: Don
rem Date: 2026-07-28
rem Version: 1.0.0
setlocal

python "%~dp0YiCore\scripts\yi_create_app.py" --output-root "%~dp0applications" %*
exit /b %ERRORLEVEL%
