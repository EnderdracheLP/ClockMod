# Clock Mod
[![NDK build Latest](https://github.com/EnderdracheLP/ClockMod/actions/workflows/buildMod.yml/badge.svg)](https://github.com/EnderdracheLP/ClockMod/actions/workflows/buildMod.yml)

Displays the time and optionally the battery percentage in the game.

## Building for Quest 1.47.0

With QPM2, PowerShell 7, CMake and Ninja on PATH, run the following from the repository root.

    qpm2 ndk resolve --download
    qpm2 restore
    pwsh ./buildQMOD.ps1 -release

## Building for Quest 1.40.8

Both targets compile the same src, include and shared directories. The legacy
CMake project defines BS_1_40_8 and uses QPM 1 and NDK 27.2.12479018.
Set ANDROID_NDK_HOME to that NDK or put its absolute path in legacy/ndkpath.txt.
Run these commands in PowerShell from the repository root.

    Copy-Item Cover.jpg legacy/
    Set-Location legacy
    qpm restore
    $version = (Get-Content qpm.json -Raw | ConvertFrom-Json).info.version
    qpm qmod zip -f Cover.jpg -i ./build/ -i ./extern/libs/ "ClockMod_${version}_BS1.40.8.qmod"
    ../verify-qmod.ps1 "ClockMod_${version}_BS1.40.8.qmod" $version 1.40.8_7379

## Dual release

Keep the local versions in qpm2.json and legacy/qpm.json synchronized with
their lockfiles. CI uses the modern build version for both jobs, including
tag and prerelease builds. Each draft includes both game-specific QMODs.
Install only the one matching your game. The standalone library and symbols
in the release are from the 1.47.0 build.

## Credits

For creating the original Mod
* [ChillGunner](https://github.com/ChillGunner) - [ClockMod](https://github.com/ChillGunner/ClockMod)

Credits

* [zoller27osu](https://github.com/zoller27osu), [Sc2ad](https://github.com/Sc2ad) and [jakibaki](https://github.com/jakibaki) - [beatsaber-hook](https://github.com/sc2ad/beatsaber-hook)
* [raftario](https://github.com/raftario) 
* [Lauriethefish](https://github.com/Lauriethefish) and [danrouse](https://github.com/danrouse) for [this template](https://github.com/Lauriethefish/quest-mod-template)
