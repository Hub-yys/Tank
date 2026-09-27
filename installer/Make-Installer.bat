@echo off
rem Double-click one-click packaging -> ..\dist\TankSetup-<version>.exe
rem Version logic lives in Make-Installer.ps1; the actual build/pack pipeline is
rem the project root's package.ps1. Override the version with:  Make-Installer.bat 2.0.0
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Make-Installer.ps1" %*
echo.
pause
