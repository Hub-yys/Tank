@echo off
rem 双击这个文件即可一键打包（真正的逻辑在 package.ps1 里）
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0package.ps1" %*
echo.
pause
