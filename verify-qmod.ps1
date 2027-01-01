param(
    [Parameter(Mandatory)][string]$Path,
    [Parameter(Mandatory)][string]$Version,
    [Parameter(Mandatory)][ValidateSet('1.40.8_7379','1.47.0_38915')][string]$Game
)
$ErrorActionPreference = 'Stop'
$zip = [IO.Compression.ZipFile]::OpenRead((Resolve-Path $Path).Path)
try {
    $reader = [IO.StreamReader]::new($zip.GetEntry('mod.json').Open())
    try { $mod = $reader.ReadToEnd() | ConvertFrom-Json } finally { $reader.Dispose() }
    if ($mod.id -cne 'ClockMod' -or $mod.version -cne $Version -or
        $mod.packageVersion -cne $Game -or $mod.packageId -cne 'com.beatgames.beatsaber') {
        throw "Unexpected QMOD identity in $Path"
    }
    if ($mod.lateModFiles -notcontains 'libClockMod.so' -or !$mod.dependencies.Count) {
        throw "Missing ClockMod library declaration or dependencies in $Path"
    }
    foreach ($file in @($mod.lateModFiles) + @($mod.libraryFiles) + @($mod.coverImage)) {
        if ($file -and !$zip.GetEntry($file).Length) { throw "Missing or empty $file in $Path" }
    }
    Write-Output "Verified ClockMod $Version for $Game ($($mod.dependencies.Count) dependencies)"
} finally { $zip.Dispose() }
