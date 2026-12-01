# Сборка Frostbyte: MSVC + Qt6 + Ninja, затем windeployqt.
# Запуск:  powershell -ExecutionPolicy Bypass -File build.ps1 -Run
param(
    [switch]$Run,
    [switch]$NoDeploy,
    [string]$QtPath = "C:\Qt\6.8.3\msvc2022_64",
    [string]$BuildDir = "build",
    [ValidateSet("Release", "Debug")] [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

function Find-VsTool([string]$relative) {
    $base = "C:\Program Files\Microsoft Visual Studio"
    if (-not (Test-Path $base)) { return $null }
    $hit = Get-ChildItem $base -Recurse -Filter (Split-Path $relative -Leaf) -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -like "*$relative" } |
        Select-Object -First 1
    if ($hit) { return $hit.FullName }
    return $null
}

$vcvars = Find-VsTool "VC\Auxiliary\Build\vcvars64.bat"
$cmake  = Find-VsTool "CMake\CMake\bin\cmake.exe"
$ninja  = Find-VsTool "CMake\Ninja\ninja.exe"

if (-not $vcvars) { throw "Не найден vcvars64.bat — установлен ли Visual Studio с C++?" }
if (-not $cmake)  { throw "Не найден cmake.exe — добавь компонент C++ CMake tools для Visual Studio" }
if (-not $ninja)  { throw "Не найден ninja.exe — добавь компонент C++ CMake tools для Visual Studio" }
if (-not (Test-Path $QtPath)) { throw "Не найден Qt: $QtPath" }

Write-Host ">> окружение MSVC" -ForegroundColor Cyan
$envLines = cmd /c "`"$vcvars`" >nul 2>&1 && set"
foreach ($line in $envLines) {
    if ($line -match '^([^=]+)=(.*)$') {
        [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
    }
}

Write-Host ">> конфигурация CMake ($Config)" -ForegroundColor Cyan
$cmakeArgs = @(
    "-S", "$root",
    "-B", "$(Join-Path $root $BuildDir)",
    "-G", "Ninja",
    "-DCMAKE_BUILD_TYPE=$Config",
    "-DCMAKE_MAKE_PROGRAM=$ninja",
    "-DCMAKE_PREFIX_PATH=$QtPath",
    "-DCMAKE_C_COMPILER=cl",
    "-DCMAKE_CXX_COMPILER=cl"
)
& $cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

Write-Host ">> сборка" -ForegroundColor Cyan
& $cmake --build (Join-Path $root $BuildDir)
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

$exe = Join-Path (Join-Path $root $BuildDir) "Frostbyte.exe"
if (-not (Test-Path $exe)) { throw "Не найден $exe" }

if (-not $NoDeploy) {
    $deploy = Join-Path $QtPath "bin\windeployqt.exe"
    Write-Host ">> windeployqt" -ForegroundColor Cyan
    & $deploy --release --no-translations --no-system-d3d-compiler --no-opengl-sw --no-quick-import $exe
    if ($LASTEXITCODE -ne 0) { Write-Warning "windeployqt завершился с кодом $LASTEXITCODE" }
}

Write-Host ">> готово: $exe" -ForegroundColor Green

if ($Run) {
    Start-Process -FilePath $exe -WorkingDirectory (Split-Path -Parent $exe)
}
