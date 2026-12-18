@echo off
rem Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
rem SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
rem
rem Windows wrapper for tools\build.py:     build examples\hello.c
rem Needs Python 3 (https://www.python.org/downloads/, tick "Add python.exe to PATH")
rem and cc65 (https://cc65.github.io): add its bin folder to PATH, or set CC65_HOME.
rem NOT TESTED ON WINDOWS yet: tell the author what breaks.
setlocal
set "SDK=%~dp0"

where py >nul 2>nul
if %errorlevel%==0 goto use_py
where python >nul 2>nul
if %errorlevel%==0 goto use_python
echo Python 3 not found. Install it from https://www.python.org/downloads/
exit /b 1

:use_py
py -3 "%SDK%tools\build.py" %*
exit /b %errorlevel%

:use_python
python "%SDK%tools\build.py" %*
exit /b %errorlevel%
