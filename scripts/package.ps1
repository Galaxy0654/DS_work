[CmdletBinding()]
param(
    [string]$Output = ""
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $projectRoot "build\MinesweeperCourseProject.zip"
} elseif (-not [System.IO.Path]::IsPathRooted($Output)) {
    $Output = Join-Path $projectRoot $Output
}

$outputDirectory = Split-Path -Parent $Output
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null

$items = @(
    "CMakeLists.txt",
    "build.bat",
    "README.md",
    "COURSE_PROJECT.md",
    "src",
    "assets",
    "vendor",
    "tools\mingw64",
    "scripts",
    ".vscode"
)

$missing = $items | Where-Object {
    -not (Test-Path -LiteralPath (Join-Path $projectRoot $_))
}
if ($missing) {
    throw "Missing distribution items: $($missing -join ', ')"
}

$stagingRoot = Join-Path $projectRoot "build\package\MinesweeperCourseProject"
if (Test-Path -LiteralPath (Split-Path -Parent $stagingRoot)) {
    $resolved = (Resolve-Path -LiteralPath (Split-Path -Parent $stagingRoot)).Path
    if (-not $resolved.StartsWith(
            (Join-Path $projectRoot "build"),
            [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Unsafe staging path: $resolved"
    }
    Remove-Item -LiteralPath $resolved -Recurse -Force
}
New-Item -ItemType Directory -Path $stagingRoot -Force | Out-Null

foreach ($relativePath in $items) {
    $source = Join-Path $projectRoot $relativePath
    $destination = Join-Path $stagingRoot $relativePath
    $parent = Split-Path -Parent $destination
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $destination -Recurse -Force
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
if (Test-Path -LiteralPath $Output) {
    Remove-Item -LiteralPath $Output -Force
}
[System.IO.Compression.ZipFile]::CreateFromDirectory(
    $stagingRoot,
    $Output,
    [System.IO.Compression.CompressionLevel]::Optimal,
    $false)

Write-Host "Package created: $Output"
