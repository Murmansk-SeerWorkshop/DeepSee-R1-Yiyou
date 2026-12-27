@echo off
chcp 65001 >nul
cd /d "%~dp0"
set "REL="
set /p REL=<active
if not exist "%REL%\engine\scripts\data\processed\seer_unity.sqlite" (
    echo [提示] 首次运行需要初始化 WSL 环境并生成本地游戏数据，正在打开初始化脚本...
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\setup_wsl.ps1"
    if errorlevel 1 (
        pause
        exit /b 1
    )
)
start "" "%~dp0app\SeerAssistant.exe"
