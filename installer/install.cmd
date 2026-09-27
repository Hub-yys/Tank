@echo off
setlocal EnableExtensions
chcp 936 >nul

rem ============================================================
rem  坦克大战 安装脚本
rem  由安装包自动调用；也支持手动指定目录：
rem     install.cmd /D "D:\Games\Tank"      装到指定目录
rem     install.cmd /S /D "D:\Games\Tank"   静默安装（不提问、不启动游戏）
rem  默认装到 %LOCALAPPDATA%\Programs\Tank —— 不需要管理员权限
rem ============================================================

set "DEST=%LOCALAPPDATA%\Programs\Tank"
set "SILENT=0"

:parse
if "%~1"=="" goto run
if /i "%~1"=="/S" ( set "SILENT=1" & shift & goto parse )
if /i "%~1"=="/D" ( set "DEST=%~2" & shift & shift & goto parse )
shift
goto parse

:run
echo.
echo   ==================================================
echo     坦克大战  Tank   —— 安装程序
echo   ==================================================
echo     安装位置：%DEST%
echo.

if not exist "%DEST%" mkdir "%DEST%" 2>nul
if not exist "%DEST%" (
    echo   [错误] 无法创建安装目录，请换个位置或用管理员身份运行。
    pause
    exit /b 1
)

echo   正在复制文件...
robocopy "%~dp0." "%DEST%" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 (
    echo   [错误] 复制文件失败。
    pause
    exit /b 1
)
rem 这两个只是安装过程用的，装完就不需要留在游戏目录里了
del /q "%DEST%\install.cmd" 2>nul

echo   正在创建快捷方式、登记卸载信息...
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tank_reg.ps1" -Action install -Dest "%DEST%" >nul 2>&1

echo.
echo   安装完成！桌面和开始菜单里都能找到「坦克大战」。
echo   卸载：控制面板 - 程序和功能，或运行安装目录下的 uninstall.cmd
echo.

if "%SILENT%"=="1" exit /b 0

choice /c YN /t 10 /d N /n /m "  现在启动游戏？[Y/N]（10 秒后自动跳过）"
if errorlevel 2 goto end
start "" "%DEST%\Tank.exe"
:end
exit /b 0
