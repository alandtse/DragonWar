# Dragon War - DLL

DLL for Dragon War - A Dragon Overhaul

- [Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/51310)
- [NG DLL](https://www.nexusmods.com/skyrimspecialedition/mods/120506/)

## Build Requirements

- [Visual Studio 2026](https://visualstudio.microsoft.com/) with "Desktop development with C++"
- [CMake](https://cmake.org/) 4.2 or newer
- [Git](https://git-scm.com/downloads)
- [vcpkg](https://github.com/microsoft/vcpkg), with `VCPKG_ROOT` set to its folder

## User Requirements

- [Address Library for SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
  - Needed for SSE/AE
- [VR Address Library for SKSEVR](https://www.nexusmods.com/skyrimspecialedition/mods/58101)
  - Needed for VR

## Clone and Build

```
git clone --recursive https://github.com/alandtse/DragonWar.git
cd DragonWar
cmake --preset vs2026-windows-vcpkg
cmake --build --preset release
```

The DLL is written to `build/Release`.

## Releases

Merges to `main` are released automatically from their
[Conventional Commit](https://www.conventionalcommits.org/) messages: `fix:` is a patch,
`feat:` a minor and a breaking change a major release. The release carries the packaged
plugin. It is also uploaded to Nexus when the repository variable `NEXUS_AUTO_UPLOAD` is
`true` and the `UNEX_APIKEY` secret is set; otherwise that step only reports what it would do.

## License

[GPL-3.0-or-later](LICENSE).
