param([Alias("rebuild")][switch]$clean, [switch]$release)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if ($clean -and (Test-Path build/quest/build.ninja)) {
        qpm2 s clean
        if ($LASTEXITCODE) { exit $LASTEXITCODE }
    }
    qpm2 s build
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
