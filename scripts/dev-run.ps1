param(
    [string]$VcpkgRoot = "C:\vcpkg",
    [string]$Triplet = "x64-mingw-dynamic",
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [switch]$InstallMissing,
    [switch]$NoRun
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$buildScript = Join-Path $PSScriptRoot "build.ps1"
$stageScript = Join-Path $PSScriptRoot "stage-runtime.ps1"
$exePath = Join-Path $projectRoot "build\kingdom_builder.exe"

if (-not (Test-Path $buildScript)) {
    Write-Error "Missing script: $buildScript"
}

if (-not (Test-Path $stageScript)) {
    Write-Error "Missing script: $stageScript"
}

& $buildScript -VcpkgRoot $VcpkgRoot -Triplet $Triplet -Config $Config -InstallMissing:$InstallMissing
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& $stageScript -VcpkgRoot $VcpkgRoot -Triplet $Triplet -BuildDir "build"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if (-not (Test-Path $exePath)) {
    Write-Error "Built executable not found: $exePath"
}

if ($NoRun) {
    Write-Host "Build + DLL staging complete. Skipping launch due to -NoRun."
    Write-Host "Run with: $exePath"
    exit 0
}

Write-Host "Launching: $exePath"
Start-Process -FilePath $exePath -WorkingDirectory (Split-Path -Parent $exePath)
