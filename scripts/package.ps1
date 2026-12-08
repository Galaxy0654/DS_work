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
    "scripts",
    ".vscode"
) | ForEach-Object { Join-Path $projectRoot $_ }

$missing = $items | Where-Object { -not (Test-Path -LiteralPath $_) }
if ($missing) {
    throw "Missing distribution items: $($missing -join ', ')"
}

Compress-Archive -LiteralPath $items -DestinationPath $Output -Force
Write-Host "Package created: $Output"
