@echo off
rem Compiles every .sma in this folder into ..\plugins\ (like AMX Mod X's compile.exe)
cd /d "%~dp0"
if not exist ..\plugins mkdir ..\plugins
for %%f in (*.sma) do (
    echo %%f
    wrxcc.exe "%%f" -o"..\plugins\%%~nf.wrx" -v0
)
pause
