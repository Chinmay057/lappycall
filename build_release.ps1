# PowerShell script to build and package the Lappycall Desktop Application

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$desktopDir = Join-Path $scriptDir "desktop"
$buildDir = Join-Path $desktopDir "build-release"
$outputDir = Join-Path $scriptDir "LappyCall_Windows"

Write-Host "--- Lappycall Windows Packager ---" -ForegroundColor Cyan
Write-Host "Creating build directory..."
if (Test-Path $buildDir) { Remove-Item -Recurse -Force $buildDir }
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

if (Test-Path $outputDir) { Remove-Item -Recurse -Force $outputDir }
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null

Write-Host "Running CMake configure..." -ForegroundColor Cyan
Set-Location $buildDir
cmake .. -DCMAKE_BUILD_TYPE=Release

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configure failed. Do you have CMake and a compiler (MinGW/MSVC) installed?" -ForegroundColor Red
    exit $LASTEXITCODE
}

Write-Host "Building project..." -ForegroundColor Cyan
cmake --build . --config Release

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed." -ForegroundColor Red
    exit $LASTEXITCODE
}

Write-Host "Copying executable to output folder..." -ForegroundColor Cyan
# Determine where the executable was placed
$exePath = ""
if (Test-Path "Release\LappycallDesktop.exe") {
    $exePath = "Release\LappycallDesktop.exe"
} elseif (Test-Path "LappycallDesktop.exe") {
    $exePath = "LappycallDesktop.exe"
}

if ($exePath -eq "") {
    Write-Host "Executable not found!" -ForegroundColor Red
    exit 1
}

Copy-Item $exePath -Destination $outputDir

Write-Host "Running windeployqt to bundle DLLs..." -ForegroundColor Cyan
# Find windeployqt.exe using standard paths if not in PATH
$windeployqt = "windeployqt"
try {
    $windeployqtPath = (Get-Command windeployqt -ErrorAction Stop).Source
} catch {
    Write-Host "windeployqt not found in PATH. It is usually located in your Qt bin directory." -ForegroundColor Yellow
}

Invoke-Expression "$windeployqt `"$outputDir\LappycallDesktop.exe`""

Write-Host "Done! The standalone application is located in:" -ForegroundColor Green
Write-Host $outputDir -ForegroundColor Green
Write-Host "You can ZIP this folder and distribute it." -ForegroundColor Green
