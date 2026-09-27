<#
  坦克大战 —— 一键打包
  =====================================================================
  做三件事：Release 编译 → 组装发布目录 → 生成 exe 安装包
  用法：双击同目录的 package.bat，或者在这里右键「使用 PowerShell 运行」
        指定版本号：  .\package.ps1 -Version 1.2.0
  产物：dist\TankSetup-<版本>.exe（双击即安装）
  打包工具：优先用 Inno Setup（装了就用，安装界面更正规），
            没装则退回 Windows 自带的 IExpress（零依赖）。
#>
param([string]$Version = '1.0.0')

$ErrorActionPreference = 'Stop'
$Root = $PSScriptRoot
if (-not $Root) { $Root = Split-Path -Parent $MyInvocation.MyCommand.Path }

# ── 工具路径（换机器改这几行）──────────────────────────────────────
$Cmake   = 'D:\CLion 2026.2.1\bin\cmake\win\x64\bin\cmake.exe'
$Ninja   = 'D:\CLion 2026.2.1\bin\ninja\win\x64\ninja.exe'
$Mingw   = 'D:\CLion 2026.2.1\bin\mingw\bin'
$SfmlBin = 'D:\C++ Repository\SFML-2.6.1\bin'

$Build = Join-Path $Root 'cmake-build-release'
$Stage = Join-Path $Root 'dist\staging'
$Out   = Join-Path $Root ("dist\TankSetup-$Version.exe")
$distDir = Join-Path $Root "dist"

function Say($m)  { Write-Host $m }
function Head($n, $t) { Write-Host ""; Write-Host "--- [$n/4] $t ---" -ForegroundColor Cyan }
function Die($m)  { Write-Host "[错误] $m" -ForegroundColor Red; exit 1 }

Write-Host "============================================================" -ForegroundColor Green
Write-Host "  坦克大战 打包   版本 $Version" -ForegroundColor Green
Write-Host "  项目目录 $Root" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green

# ── 1/4 配置 ─────────────────────────────────────────────────────
Head 1 '配置 Release 构建'
foreach ($p in @($Cmake, $Ninja, (Join-Path $Mingw 'c++.exe'), (Join-Path $SfmlBin 'sfml-graphics-2.dll'))) {
    if (-not (Test-Path $p)) { Die "找不到 $p（请修改脚本顶部的工具路径）" }
}
$cmakeArgs = @('-S', $Root, '-B', $Build, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release',
    "-DCMAKE_C_COMPILER=$Mingw\gcc.exe",
    "-DCMAKE_CXX_COMPILER=$Mingw\c++.exe",
    "-DCMAKE_MAKE_PROGRAM=$Ninja",
    '-DCMAKE_EXE_LINKER_FLAGS=-static-libgcc -static-libstdc++')
& $Cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) { Die 'CMake 配置失败' }

# ── 2/4 编译 ─────────────────────────────────────────────────────
Head 2 '编译 Release'
& $Cmake --build $Build
if ($LASTEXITCODE -ne 0) { Die '编译失败' }

# ── 3/4 组装发布目录 ─────────────────────────────────────────────
Head 3 '组装发布目录'
if (Test-Path $Stage) { Remove-Item $Stage -Recurse -Force }
New-Item -ItemType Directory -Path $Stage -Force | Out-Null

$exe = Join-Path $Build 'bin\Tank.exe'
if (-not (Test-Path $exe)) { Die "没找到编译好的 $exe" }
Copy-Item $exe $Stage -Force

# SFML 运行库（Release 版，不带 -d 后缀）
foreach ($n in 'sfml-graphics-2', 'sfml-window-2', 'sfml-system-2', 'sfml-audio-2', 'sfml-network-2', 'openal32') {
    $src = Join-Path $SfmlBin "$n.dll"
    if (-not (Test-Path $src)) { Die "缺少 $src" }
    Copy-Item $src $Stage -Force
}

# GCC 运行库；libstdc++ 原始文件带调试信息（25MB），strip 一下就 2MB
foreach ($n in 'libgcc_s_seh-1.dll', 'libwinpthread-1.dll') {
    Copy-Item (Join-Path $Mingw $n) $Stage -Force
}
$strip = Join-Path $Mingw 'strip.exe'
$dstLib = Join-Path $Stage 'libstdc++-6.dll'
if (Test-Path $strip) {
    & $strip --strip-unneeded -o $dstLib (Join-Path $Mingw 'libstdc++-6.dll')
}
if (-not (Test-Path $dstLib)) { Copy-Item (Join-Path $Mingw 'libstdc++-6.dll') $Stage -Force }

# 游戏资源 + 安装/卸载组件
foreach ($d in 'img', 'audio', 'map', 'level') {
    Copy-Item (Join-Path $Root $d) $Stage -Recurse -Force
}
foreach ($f in 'install.cmd', 'uninstall.cmd', 'tank_reg.ps1') {
    $src = Join-Path $Root "installer\$f"
    if (-not (Test-Path $src)) { Die "缺少 $src" }
    Copy-Item $src $Stage -Force
}

$files = Get-ChildItem $Stage -Recurse -File
$size = [math]::Round((($files | Measure-Object Length -Sum).Sum) / 1MB, 1)
Say ("    共 {0} 个文件，{1} MB" -f $files.Count, $size)

# ── 4/4 生成安装包 ───────────────────────────────────────────────
Head 4 '生成安装包'
$iscc = @(
    (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if ($iscc) {
    Say "    使用 Inno Setup：$iscc"
    & $iscc /Qp "/DMyVersion=$Version" "/DMyStage=$Stage" "/DMyOutDir=$distDir" (Join-Path $Root 'installer\tank.iss')
    if ($LASTEXITCODE -ne 0) { Die 'Inno Setup 编译失败' }
} else {
    Say '    未检测到 Inno Setup，改用系统自带 IExpress（装 Inno Setup 后可换成正规安装向导）'
    $sed = Join-Path $Root 'dist\tank.sed'
    $lines = @(
        '[Version]', 'Class=IEXPRESS', 'SEDVersion=3',
        '[Options]',
        'PackagePurpose=InstallApp',
        'ShowInstallProgramWindow=1',
        'HideExtractAnimation=1',
        'UseLongFileName=1',
        'InsideCompressed=0',
        'CAB_FixedSize=0',
        'CAB_ResvCodeSigning=0',
        'RebootMode=N',
        'InstallPrompt=',
        'DisplayLicense=',
        'FinishMessage=',
        "TargetName=$Out",
        'FriendlyName=坦克大战 安装程序',
        'AppLaunched=install.cmd',
        'PostInstallCmd=<None>',
        'AdminQuietInstCmd=',
        'UserQuietInstCmd=',
        'SourceFiles=SourceFiles'
    )
    # IExpress 的文件清单要写成 FILE0/FILE1… 变量 + %FILE0%= 引用，直接写文件名它不认
    $rel = $files | ForEach-Object { $_.FullName.Substring($Stage.Length + 1) }
    $lines += '[Strings]'
    for ($i = 0; $i -lt $rel.Count; $i++) { $lines += ('FILE{0}="{1}"' -f $i, $rel[$i]) }
    $lines += '[SourceFiles]'
    $lines += "SourceFiles0=$Stage\"
    $lines += '[SourceFiles0]'
    for ($i = 0; $i -lt $rel.Count; $i++) { $lines += ('%FILE{0}%=' -f $i) }
    $lines | Set-Content -Path $sed -Encoding Default   # ANSI，IExpress 就吃这个
    if (Test-Path $Out) { Remove-Item $Out -Force }
    & (Join-Path $env:SystemRoot 'System32\iexpress.exe') /N /Q $sed
    if ($LASTEXITCODE -ne 0 -and -not (Test-Path $Out)) { Die 'IExpress 打包失败' }
}

if (-not (Test-Path $Out)) { Die "没有生成 $Out" }
$final = Get-Item $Out
Write-Host ""
Write-Host "============================================================" -ForegroundColor Green
Write-Host ("  完成：{0}" -f $final.FullName) -ForegroundColor Green
Write-Host ("  大小：{0} MB" -f [math]::Round($final.Length / 1MB, 1)) -ForegroundColor Green
Write-Host "  双击它即可安装（默认装到 %LOCALAPPDATA%\Programs\Tank）" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green
