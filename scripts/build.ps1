param(
    [string]$VcpkgRoot = "C:\vcpkg",
    [string]$Triplet,
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [switch]$InstallMissing
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$mainFile = Join-Path $projectRoot "src\main.c"
$simFile = Join-Path $projectRoot "src\sim.c"
$renderFile = Join-Path $projectRoot "src\render.c"
$spritesFile = Join-Path $projectRoot "src\sprites.c"
$uiFile = Join-Path $projectRoot "src\ui.c"
$audioFile = Join-Path $projectRoot "src\audio.c"
$saveFile = Join-Path $projectRoot "src\save.c"
$combatFile = Join-Path $projectRoot "src\combat.c"
$metaFile = Join-Path $projectRoot "src\meta.c"
$buildDir = Join-Path $projectRoot "build"
$outFile = Join-Path $buildDir "kingdom_builder.exe"
$vcpkgExe = Join-Path $VcpkgRoot "vcpkg.exe"

if (-not (Test-Path $mainFile)) {
    Write-Error "Source file not found: $mainFile"
}

if (-not (Test-Path $simFile)) {
    Write-Error "Source file not found: $simFile"
}

if (-not (Test-Path $renderFile)) {
    Write-Error "Source file not found: $renderFile"
}

if (-not (Test-Path $spritesFile)) {
    Write-Error "Source file not found: $spritesFile"
}

if (-not (Test-Path $uiFile)) {
    Write-Error "Source file not found: $uiFile"
}

if (-not (Test-Path $audioFile)) {
    Write-Error "Source file not found: $audioFile"
}

if (-not (Test-Path $saveFile)) {
    Write-Error "Source file not found: $saveFile"
}

if (-not (Test-Path $combatFile)) {
    Write-Error "Source file not found: $combatFile"
}

if (-not (Test-Path $metaFile)) {
    Write-Error "Source file not found: $metaFile"
}

if (-not (Get-Command gcc -ErrorAction SilentlyContinue)) {
    Write-Error "gcc not found on PATH. Install MinGW and ensure gcc is on PATH."
}

if (-not (Test-Path $vcpkgExe)) {
    Write-Error "vcpkg.exe not found at: $vcpkgExe"
}

$candidateTriplets = @()
if ($Triplet) {
    $candidateTriplets += $Triplet
} else {
    $candidateTriplets += @(
        "x64-mingw-dynamic",
        "x64-mingw-static",
        "x86-mingw-dynamic",
        "x86-mingw-static",
        "x64-windows"
    )
}

function Find-RaylibInTriplet {
    param(
        [string]$Root,
        [string]$T,
        [string]$BuildConfig
    )

    $tripletRoot = Join-Path $Root "installed\$T"
    $includeDir = Join-Path $tripletRoot "include"
    $libDir = Join-Path $tripletRoot "lib"
    if ($BuildConfig -eq "Debug") {
        $libDir = Join-Path $tripletRoot "debug\lib"
    }

    $header = Join-Path $includeDir "raylib.h"
    $raylibA = Join-Path $libDir "libraylib.a"
    $raylibDllA = Join-Path $libDir "libraylib.dll.a"
    $raylibLib = Join-Path $libDir "raylib.lib"

    if ((Test-Path $header) -and ((Test-Path $raylibA) -or (Test-Path $raylibDllA) -or (Test-Path $raylibLib))) {
        return @{
            Triplet = $T
            IncludeDir = $includeDir
            LibDir = $libDir
        }
    }

    return $null
}

$selection = $null
foreach ($t in $candidateTriplets) {
    $found = Find-RaylibInTriplet -Root $VcpkgRoot -T $t -BuildConfig $Config
    if ($found) {
        $selection = $found
        break
    }
}

if (-not $selection -and $InstallMissing) {
    $installTriplet = if ($Triplet) { $Triplet } else { "x64-mingw-dynamic" }
    Write-Host "raylib not found. Installing with vcpkg for $installTriplet ..."
    & $vcpkgExe install "raylib:$installTriplet"

    $selection = Find-RaylibInTriplet -Root $VcpkgRoot -T $installTriplet -BuildConfig $Config
}

if (-not $selection) {
    Write-Host "Could not find raylib in vcpkg installed triplets under $VcpkgRoot\installed."
    Write-Host "Try installing with one of these commands:"
    Write-Host "  C:\vcpkg\vcpkg.exe install raylib:x64-mingw-dynamic"
    Write-Host "  C:\vcpkg\vcpkg.exe install raylib:x64-mingw-static"
    Write-Host "Then run this script again."
    exit 1
}

New-Item -Path $buildDir -ItemType Directory -Force | Out-Null

Write-Host "Using triplet: $($selection.Triplet)"
Write-Host "Compiling: $mainFile"
Write-Host "Compiling: $simFile"
Write-Host "Compiling: $renderFile"
Write-Host "Compiling: $spritesFile"
Write-Host "Compiling: $uiFile"
Write-Host "Compiling: $audioFile"
Write-Host "Compiling: $saveFile"
Write-Host "Compiling: $combatFile"
Write-Host "Compiling: $metaFile"

$gccArgs = @(
    $mainFile,
    $simFile,
    $renderFile,
    $spritesFile,
    $uiFile,
    $audioFile,
    $saveFile,
    $combatFile,
    $metaFile,
    "-o", $outFile,
    "-I$($selection.IncludeDir)",
    "-L$($selection.LibDir)",
    "-lraylib",
    "-lopengl32",
    "-lgdi32",
    "-lwinmm"
)

& gcc @gccArgs
if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed."
}

Write-Host "Build succeeded: $outFile"
Write-Host "Run with: $outFile"
