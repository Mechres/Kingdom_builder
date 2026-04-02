param(
    [string]$VcpkgRoot = "C:\vcpkg",
    [string]$Triplet = "x64-mingw-dynamic",
    [string]$BuildDir = "build"
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$targetDir = Join-Path $projectRoot $BuildDir
$tripletBin = Join-Path $VcpkgRoot "installed\$Triplet\bin"

if (-not (Test-Path $targetDir)) {
    New-Item -Path $targetDir -ItemType Directory -Force | Out-Null
}

if (-not (Test-Path $tripletBin)) {
    Write-Error "Triplet bin folder not found: $tripletBin"
}

$copied = @()

# Stage vcpkg runtime DLLs used by raylib/glfw.
Get-ChildItem -Path $tripletBin -Filter *.dll -File | ForEach-Object {
    Copy-Item -Path $_.FullName -Destination $targetDir -Force
    $copied += $_.Name
}

# Stage common MinGW runtime DLLs when available.
$gccCmd = Get-Command gcc -ErrorAction SilentlyContinue
if ($gccCmd) {
    $gccDir = Split-Path -Parent $gccCmd.Source
    $runtimeNames = @(
        "libgcc_s_seh-1.dll",
        "libstdc++-6.dll",
        "libwinpthread-1.dll"
    )

    foreach ($name in $runtimeNames) {
        $candidate = Join-Path $gccDir $name
        if (Test-Path $candidate) {
            Copy-Item -Path $candidate -Destination $targetDir -Force
            if ($copied -notcontains $name) {
                $copied += $name
            }
        }
    }
}

if ($copied.Count -eq 0) {
    Write-Host "No DLLs copied."
    exit 1
}

Write-Host "Staged DLLs to: $targetDir"
$copied | Sort-Object | ForEach-Object { Write-Host " - $_" }
