[CmdletBinding()]
param(
    [string]$Source = "1.cpp",
    [string]$Output = "",
    [switch]$Run
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$egeRoot = Join-Path $projectRoot "ege"

$compiler = $null
$ucrtCompiler = "C:\msys64\ucrt64\bin\g++.exe"
if (Test-Path $ucrtCompiler) {
    $compiler = $ucrtCompiler
} else {
    $gxxCommand = Get-Command "g++" -ErrorAction SilentlyContinue
    if ($gxxCommand) {
        $compiler = $gxxCommand.Source
    }
}

if (-not $compiler) {
    throw "g++ was not found. Install MinGW-w64 or add its bin directory to PATH."
}

# MSYS2 GCC needs its adjacent runtime DLLs while launching cc1plus.
$compilerBin = Split-Path -Parent $compiler
$env:PATH = "$compilerBin;$env:PATH"

if (-not [System.IO.Path]::IsPathRooted($Source)) {
    $Source = Join-Path $projectRoot $Source
}
$Source = [System.IO.Path]::GetFullPath($Source)

if (-not (Test-Path -LiteralPath $Source -PathType Leaf)) {
    throw "Source file not found: $Source"
}
if ((Get-Item -LiteralPath $Source).Length -eq 0) {
    throw "Source file is empty: $Source"
}

if ([string]::IsNullOrWhiteSpace($Output)) {
    $fileName = [System.IO.Path]::GetFileNameWithoutExtension($Source)
    $Output = Join-Path $projectRoot "build\bin\$fileName.exe"
} elseif (-not [System.IO.Path]::IsPathRooted($Output)) {
    $Output = Join-Path $projectRoot $Output
}
$Output = [System.IO.Path]::GetFullPath($Output)

$outputDir = Split-Path -Parent $Output
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null

$arguments = @(
    "-std=c++17",
    "-O2",
    "-Wall",
    "-Wextra",
    "-D_FORTIFY_SOURCE=0",
    "-I$($egeRoot)\include",
    $Source,
    "-L$($egeRoot)\lib",
    "-lgraphics",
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
    $Output
)

Write-Host "Compiler: $compiler"
& $compiler --version | Select-Object -First 1
Write-Host "Building: $Source"
& $compiler @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Compilation failed with exit code $LASTEXITCODE."
}

Write-Host "Built: $Output"

if ($Run) {
    $process = Start-Process -FilePath $Output -WorkingDirectory $projectRoot -PassThru -Wait
    if ($process.ExitCode -ne 0) {
        throw "Program exited with code $($process.ExitCode)."
    }
}
