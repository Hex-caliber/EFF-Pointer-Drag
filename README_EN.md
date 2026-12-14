# EFF Pointer Drag

[Windows x64 downloads](https://github.com/lloyd309/EFF-Pointer-Drag/releases/latest) · [简体中文](README.md)

Unofficial experimental build based on [ssice-a/EFF](https://github.com/ssice-a/EFF) 2.0.27. Drag a supported character rig with the left mouse button and release it to see the damped spring return. Compatibility depends on the rig and camera. Review the game rules before using third-party software.

## Install

1. Close the game. Back up your working EFF 2.0.27 DLL and any older pointer mod outside the game folder.
2. Merge the plugin folder from **EFF-Pointer-Drag-v6.1.0-win-x64.zip** into the game directory. This replaces plugin/eff.dll. Keep your eff.ini. Enable only one copy of EFF_Pointer_Drag. The INI alone cannot provide the runtime feature.
3. Enable dragging in the EFF-Pointer-Drag author panel. Close the panel and drag the upper chest in the 3D model viewer with a visible cursor.

Higher damping reduces oscillation. Lower the movement limit if clothing clips. A larger picking sphere can select points outside the silhouette. Ardelia may move the upper torso as a unit. This fallback still needs in-game verification.

To uninstall, close the game, remove the pointer mod and restore the backed-up files. EFF updates may replace the runtime.

## Build and license

Extract **EFF-Pointer-Drag-v6.1.0-source.zip**. Run build.cmd from a VS 2022 x64 Native Tools prompt with Windows SDK installed. The script runs math tests and builds bin/eff.dll. Root-level runtime files mirror the modified files in src in the source archive.

Modified 2026-12-14 for pointer input, picking, rig binding, spring dynamics and author controls. [AGPL-3.0](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES).
