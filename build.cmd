@echo off
cd /d "%~dp0"
if not exist ZFileManagerData mkdir ZFileManagerData
call Source\build.cmd || exit /b 1
call Setup\build.cmd || exit /b 1
