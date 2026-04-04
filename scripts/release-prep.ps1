param(
    [string]$VcpkgRoot = "C:\vcpkg",
    [string]$Triplet = "x64-mingw-dynamic",
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [switch]$InstallMissing
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$buildScript = Join-Path $PSScriptRoot "build.ps1"
$stageScript = Join-Path $PSScriptRoot "stage-runtime.ps1"
$exePath = Join-Path $projectRoot "build\kingdom_builder.exe"

Write-Host "=== Release Prep ==="
Write-Host "Project: $projectRoot"
Write-Host "Triplet: $Triplet | Config: $Config"

& $buildScript -VcpkgRoot $VcpkgRoot -Triplet $Triplet -Config $Config -InstallMissing:$InstallMissing
if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed during release prep."
}

& $stageScript -VcpkgRoot $VcpkgRoot -Triplet $Triplet -BuildDir "build"
if ($LASTEXITCODE -ne 0) {
    Write-Error "DLL staging failed during release prep."
}

if (-not (Test-Path $exePath)) {
    Write-Error "Expected executable missing: $exePath"
}

Write-Host "Release prep succeeded."
Write-Host "Artifact ready at: $exePath"
