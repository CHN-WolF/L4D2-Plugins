@echo off
chcp 936 >nul
setlocal enabledelayedexpansion
title 方案二辅助：配置 srcds.exe 免电源/定时器节流 (powercfg)

:: 检查管理员权限
fltmc >nul 2>&1
if errorlevel 1 (
    echo 正在请求管理员权限以调用 powercfg ...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

:MENU
cls
echo ====================================================================
echo   方案二辅助：为 srcds.exe 配置微软官方免电源节流 (powercfg)
echo ====================================================================
echo.
echo   作用：防止 Windows 10/11 在 srcds 控制台最小化或切到后台时，
echo         触发电源节流并撤回高精度定时器精度。
echo   特点：仅调用系统原生 powercfg，不改 BCD、不装驱动、随时可还原。
echo.
echo   [1] 为指定 srcds.exe 关闭电源/定时器节流（推荐）
echo   [2] 还原指定 srcds.exe 的默认电源节流设置
echo   [3] 查看当前已配置免节流的程序列表
echo   [0] 退出
echo.
set "CHOICE="
set /p "CHOICE=请输入选项编号并回车: "

if "%CHOICE%"=="1" goto DO_DISABLE
if "%CHOICE%"=="2" goto DO_RESET
if "%CHOICE%"=="3" goto DO_LIST
if "%CHOICE%"=="0" exit /b 0
goto MENU

:DO_DISABLE
call :RESOLVE_SRCDS_PATH "关闭电源/定时器节流"
if errorlevel 1 goto MENU
echo.
echo 正在执行：powercfg /powerthrottling disable /path "!SRCDS_PATH!"
powercfg /powerthrottling disable /path "!SRCDS_PATH!"
if errorlevel 1 (
    echo [失败] powercfg 返回错误，请确认已使用管理员权限运行且系统支持该命令。
) else (
    echo [成功] 已为 !SRCDS_PATH! 关闭电源与定时器节流！
)
echo.
pause
goto MENU

:DO_RESET
call :RESOLVE_SRCDS_PATH "还原默认电源节流"
if errorlevel 1 goto MENU
echo.
echo 正在执行：powercfg /powerthrottling reset /path "!SRCDS_PATH!"
powercfg /powerthrottling reset /path "!SRCDS_PATH!"
if errorlevel 1 (
    echo [提示] 还原返回非 0（可能该路径原本未在免节流列表中）。
) else (
    echo [成功] 已还原 !SRCDS_PATH! 的默认电源节流策略。
)
echo.
pause
goto MENU

:DO_LIST
echo.
echo === 当前 powercfg /powerthrottling list ===
powercfg /powerthrottling list
echo ===========================================
echo.
pause
goto MENU

:RESOLVE_SRCDS_PATH
echo.
echo 请把 srcds.exe 或开服根目录（如 E:\l4d2）直接拖入本窗口，或粘贴后回车：
set "SRCDS_PATH="
set /p "SRCDS_PATH=路径（留空返回）: "
if not defined SRCDS_PATH exit /b 1
set "SRCDS_PATH=!SRCDS_PATH:"=!"
:: 去掉末尾多余的反斜杠（保留如 E:\ 的根盘符）
if "!SRCDS_PATH:~-1!"=="\" if not "!SRCDS_PATH:~1,2!"==":\" (
    set "SRCDS_PATH=!SRCDS_PATH:~0,-1!"
) else if "!SRCDS_PATH:~-1!"=="\" if not "!SRCDS_PATH:~3,1!"=="" (
    set "SRCDS_PATH=!SRCDS_PATH:~0,-1!"
)
:: 如果输入的是目录，自动拼接 \srcds.exe
if exist "!SRCDS_PATH!\*" (
    if exist "!SRCDS_PATH!\srcds.exe" (
        set "SRCDS_PATH=!SRCDS_PATH!\srcds.exe"
    ) else if exist "!SRCDS_PATH!\..\srcds.exe" (
        for %%P in ("!SRCDS_PATH!\..\srcds.exe") do set "SRCDS_PATH=%%~fP"
    ) else (
        echo.
        echo [错误] 目录 "!SRCDS_PATH!" 下未找到 srcds.exe！
        pause
        exit /b 1
    )
)
if not exist "!SRCDS_PATH!" (
    echo.
    echo [错误] 找不到文件：!SRCDS_PATH!
    pause
    exit /b 1
)
exit /b 0
