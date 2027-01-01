param(
    [string]$qmodName = "ClockMod",
    [switch]$clean,
    [switch]$package,
    [switch]$dev,
    [switch]$release
)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $version = (Get-Content qpm2.json -Raw | ConvertFrom-Json).version
    $options = @()
    if ($package) { $options += '--skip_build' }
    elseif ($clean -and (Test-Path build/quest/build.ninja)) { $options += '--clean' }
    qpm2 qmod zip @options "${qmodName}_$version.qmod"
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
