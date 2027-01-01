# Clock Mod
[![NDK build Latest](https://github.com/EnderdracheLP/ClockMod/actions/workflows/buildMod.yml/badge.svg)](https://github.com/EnderdracheLP/ClockMod/actions/workflows/buildMod.yml)

Displays the time and optionally the battery percentage in the game.

## Building for Quest 1.47.0

With QPM2, PowerShell 7, CMake and Ninja on PATH, run the following from the repository root.

    qpm2 ndk resolve --download
    qpm2 restore
    pwsh ./buildQMOD.ps1 -release

## Credits

For creating the original Mod
* [ChillGunner](https://github.com/ChillGunner) - [ClockMod](https://github.com/ChillGunner/ClockMod)

Credits

* [zoller27osu](https://github.com/zoller27osu), [Sc2ad](https://github.com/Sc2ad) and [jakibaki](https://github.com/jakibaki) - [beatsaber-hook](https://github.com/sc2ad/beatsaber-hook)
* [raftario](https://github.com/raftario) 
* [Lauriethefish](https://github.com/Lauriethefish) and [danrouse](https://github.com/danrouse) for [this template](https://github.com/Lauriethefish/quest-mod-template)
