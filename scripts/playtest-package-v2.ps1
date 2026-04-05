param(
    [string]$VcpkgRoot = "C:\vcpkg",
    [string]$Triplet = "x64-mingw-dynamic",
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [switch]$InstallMissing,
    [string]$OutputDir = "build\playtest_v2",
    [switch]$IncludeSaves
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$releasePrepScript = Join-Path $PSScriptRoot "release-prep.ps1"
$buildDir = Join-Path $projectRoot "build"
$packageDir = Join-Path $projectRoot $OutputDir
$zipPath = Join-Path $buildDir "kingdom_builder_playtest_v2.zip"
$gateDoc = Join-Path $projectRoot "docs\v4_playtest_release_gates.md"
$readmePath = Join-Path $projectRoot "README.md"

if (-not (Test-Path $releasePrepScript)) {
    Write-Error "Missing script: $releasePrepScript"
}

if (-not (Test-Path $gateDoc)) {
    Write-Error "Missing release gate doc: $gateDoc"
}

if (-not (Test-Path $readmePath)) {
    Write-Error "Missing README: $readmePath"
}

Write-Host "=== Playtest Package v2 ==="
Write-Host "Project: $projectRoot"
Write-Host "Triplet: $Triplet | Config: $Config"

& $releasePrepScript -VcpkgRoot $VcpkgRoot -Triplet $Triplet -Config $Config -InstallMissing:$InstallMissing
if ($LASTEXITCODE -ne 0) {
    Write-Error "Release prep failed while preparing playtest package."
}

if (Test-Path $packageDir) {
    Remove-Item -Path $packageDir -Recurse -Force
}

$binDir = Join-Path $packageDir "bin"
$docsDir = Join-Path $packageDir "docs"
$feedbackDir = Join-Path $packageDir "feedback"

New-Item -Path $packageDir -ItemType Directory -Force | Out-Null
New-Item -Path $binDir -ItemType Directory -Force | Out-Null
New-Item -Path $docsDir -ItemType Directory -Force | Out-Null
New-Item -Path $feedbackDir -ItemType Directory -Force | Out-Null

$exePath = Join-Path $buildDir "kingdom_builder.exe"
if (-not (Test-Path $exePath)) {
    Write-Error "Expected executable missing after release prep: $exePath"
}

Copy-Item -Path $exePath -Destination $binDir -Force
Get-ChildItem -Path $buildDir -Filter *.dll -File | ForEach-Object {
    Copy-Item -Path $_.FullName -Destination $binDir -Force
}

$assetSource = Join-Path $buildDir "assets"
if (Test-Path $assetSource) {
    Copy-Item -Path $assetSource -Destination $packageDir -Recurse -Force
}

if ($IncludeSaves) {
    $savesSource = Join-Path $buildDir "saves"
    if (Test-Path $savesSource) {
        Copy-Item -Path $savesSource -Destination $packageDir -Recurse -Force
    }
}

Copy-Item -Path $gateDoc -Destination $docsDir -Force
Copy-Item -Path $readmePath -Destination $docsDir -Force

$bugTemplate = @"
Title:
Build: playtest_v2 ($Triplet $Config)
Environment:
Steps to Reproduce:
1.
2.
3.
Expected Result:
Actual Result:
Severity: blocker / major / minor
Evidence:
"@

$quickStart = @"
Kingdom Builder - Playtest Package v2

1) Run .\bin\kingdom_builder.exe
2) Use docs\v4_playtest_release_gates.md for V4 gate checks
3) Record issues with feedback\BUG_REPORT_TEMPLATE.txt
"@

Set-Content -Path (Join-Path $feedbackDir "BUG_REPORT_TEMPLATE.txt") -Value $bugTemplate -NoNewline
Set-Content -Path (Join-Path $packageDir "PLAYTEST_QUICKSTART.txt") -Value $quickStart -NoNewline

if (Test-Path $zipPath) {
    Remove-Item -Path $zipPath -Force
}

Compress-Archive -Path (Join-Path $packageDir "*") -DestinationPath $zipPath -Force

Write-Host "Playtest package ready: $packageDir"
Write-Host "Playtest zip ready: $zipPath"
