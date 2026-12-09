[CmdletBinding()]
param(
    [string]$Compiler = "",
    [switch]$Run
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot

function Find-Gxx {
    param([string]$Requested)

    if (-not [string]::IsNullOrWhiteSpace($Requested)) {
        if (-not (Test-Path -LiteralPath $Requested -PathType Leaf)) {
            throw "Compiler not found: $Requested"
        }
        return (Resolve-Path -LiteralPath $Requested).Path
    }

    $bundled = Join-Path $projectRoot "tools\mingw64\bin\g++.exe"
    if (Test-Path -LiteralPath $bundled -PathType Leaf) {
        return $bundled
    }

    $command = Get-Command "g++" -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidates = @(
        "C:\msys64\ucrt64\bin\g++.exe",
        "C:\msys64\mingw64\bin\g++.exe",
        "C:\mingw64\bin\g++.exe"
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return $candidate
        }
    }

    throw "g++ was not found. Install 64-bit MinGW-w64 with C++17 support or place it under tools\mingw64."
}

$gxx = Find-Gxx $Compiler
$compilerBin = Split-Path -Parent $gxx
$env:PATH = "$compilerBin;$env:PATH"

$target = (& $gxx -dumpmachine).Trim()
if ($LASTEXITCODE -ne 0 -or $target -notmatch "x86_64") {
    throw "A 64-bit MinGW-w64 compiler is required. Detected toolchain target: $target"
}

$outputDir = Join-Path $projectRoot "build\bin"
$output = Join-Path $outputDir "main.exe"
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null

$running = Get-Process -Name "main" -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -eq $output }
if ($running) {
    throw "The game is still running. Close $output before rebuilding."
}

$egeRoot = Join-Path $projectRoot "vendor\ege"
$sources = @((Join-Path $projectRoot "src\main.cpp"))
$sources += Get-ChildItem -LiteralPath (Join-Path $egeRoot "src") -Filter "*.cpp" |
    Sort-Object Name |
    Select-Object -ExpandProperty FullName

$arguments = @(
    "-std=c++17",
    "-O2",
    "-DNDEBUG",
    "-D_FORTIFY_SOURCE=0",
    "-I$(Join-Path $egeRoot 'include')",
    "-I$(Join-Path $egeRoot 'src')"
)
$arguments += $sources
$arguments += @(
    "-luser32",
    "-lgdiplus",
    "-lgdi32",
    "-limm32",
    "-lmsimg32",
    "-lole32",
    "-loleaut32",
    "-lwinmm",
    "-luuid",
    "-mwindows",
    "-static",
    "-static-libgcc",
    "-static-libstdc++",
    "-o",
    $output
)

Write-Host "Compiler: $gxx"
Write-Host "Target: $target"
& $gxx --version | Select-Object -First 1
Write-Host "Building Minesweeper and bundled EGE sources..."
& $gxx @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Compilation failed with exit code $LASTEXITCODE."
}

$sourceAssets = Join-Path $projectRoot "assets"
$targetAssets = Join-Path $outputDir "assets"
if (Test-Path -LiteralPath $targetAssets) {
    Remove-Item -LiteralPath $targetAssets -Recurse -Force
}
New-Item -ItemType Directory -Path $targetAssets -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $sourceAssets "icons") `
    -Destination $targetAssets `
    -Recurse -Force

Write-Host "Built: $output"
Write-Host "Assets: $(Join-Path $targetAssets 'icons')"

if ($Run) {
    $process = Start-Process -FilePath $output `
        -WorkingDirectory $projectRoot `
        -PassThru `
        -Wait
    if ($process.ExitCode -ne 0) {
        throw "Program exited with code $($process.ExitCode)."
    }
}
