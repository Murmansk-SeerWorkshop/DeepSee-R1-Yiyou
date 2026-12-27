#Requires -Version 5.1
<#
.SYNOPSIS
  DeepSee R1-伊优 一键环境准备脚本（WSL + Python CPU 运行库 + 本地数据构建）。
  不会修改游戏客户端，不安装任何内核驱动，不上传任何数据。
#>
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
Write-Host "=== DeepSee R1-伊优 环境检查与初始化 ===" -ForegroundColor Cyan

# 1. 检查 WSL 是否就绪
$wslOk = $false
try {
    $null = & wsl.exe -l -q 2>$null
    if ($LASTEXITCODE -eq 0) { $wslOk = $true }
} catch {}

if (-not $wslOk) {
    Write-Host "[1/3] 未检测到 WSL，正在引导安装 Ubuntu-24.04（需管理员确认，安装后可能需要重启电脑）..." -ForegroundColor Yellow
    & wsl.exe --install -d Ubuntu-24.04
    Write-Host "WSL 安装完成后，请重新双击运行本脚本完成 Python 依赖安装。" -ForegroundColor Green
    exit 0
}

$wslRoot = "/mnt/" + $Root.Substring(0,1).ToLower() + $Root.Substring(2).Replace('\', '/')
Write-Host "[1/3] WSL 已就绪，包目录：$wslRoot" -ForegroundColor Green

# 2. 在 WSL 内安装 CPU 版 PyTorch 与依赖（独立 venv 或 ./lib）
Write-Host "[2/3] 检查 WSL Python 依赖 (torch CPU, numpy, seerapi-solaris)..." -ForegroundColor Cyan
$bashCmd = @"
set -euo pipefail
cd '$wslRoot'
python3 -c 'import torch, numpy' 2>/dev/null || {
  echo '正在安装 CPU 版 PyTorch 与 numpy（仅需执行一次）...'
  python3 -m pip install --user --break-system-packages --index-url https://download.pytorch.org/whl/cpu torch numpy
}
python3 -c 'import solaris' 2>/dev/null || {
  python3 -m pip install --user --break-system-packages seerapi-solaris
}
"@
& wsl.exe -e bash -lc $bashCmd

# 3. 本地构建游戏配置数据（本公开包不含官方游戏数据）
Write-Host "[3/3] 构建本地对战配置数据 (seer_unity.sqlite & pvpBan.json)..." -ForegroundColor Cyan
& wsl.exe -e bash -lc "cd '$wslRoot' && python3 scripts/setup_data.py"

Write-Host "`n环境初始化完成！现在可以双击【启动助手.bat】启动 DeepSee R1-伊优 对战助手。" -ForegroundColor Green
