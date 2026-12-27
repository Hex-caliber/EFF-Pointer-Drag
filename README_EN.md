# EFF Pointer Drag

[Windows x64 downloads](https://github.com/Hex-caliber/EFF-Pointer-Drag/releases/latest) · [简体中文](README.md)

Unofficial experimental build based on [ssice-a/EFF](https://github.com/ssice-a/EFF) 2.0.41. Drag a supported character rig with the left mouse button and release it to see the damped spring return. Compatibility depends on the rig and camera. Review the game rules before using third-party software.

## v6.1.5 compatibility update

Built on [EFF 2.0.41](https://github.com/ssice-a/EFF/releases/tag/v2.0.41). The interaction logic and configuration are unchanged from 6.1.4. Logs still show POINTER-DRAG-v6.1.4. Check the eff.dll file version for 2.0.41.0. Cloth rebinding now skips stale bone references during stage and preview changes.

Replace the existing mod.ini in place, preserve state.ini and disable the separate pure INI test mod. Previous downloads remain under Releases.

## Install

1. Close the game. Back up your working EFF 2.0.41 DLL and any older pointer mod outside the game folder.
2. Merge the plugin folder from **EFF-Pointer-Drag-v6.1.5-win-x64.zip** into the game directory. This replaces plugin/eff.dll. Keep your eff.ini. Enable only one copy of EFF_Pointer_Drag. The INI alone cannot provide the runtime feature.
3. Enable dragging in the EFF-Pointer-Drag author panel. Drag outside the panel or close it and drag the upper chest in the 3D model viewer with a visible cursor.

Higher damping reduces oscillation. Lower the movement limit if clothing clips. A larger picking sphere can select points outside the silhouette. 

To uninstall, close the game, remove the pointer mod and restore the backed-up files. EFF updates may replace the runtime.

## Open-world camera lock

Enable dragging and the camera lock checkbox in the global Pointer Drag panel. The lock option defaults to on. Focus the game, hold **Left Ctrl + Alt**, then left-drag outside the panel. Release either modifier to unlock. Alt alone leaves the camera free.

The lock holds position, rotation and field of view. It skips model previews, stages, protected story sequences and loading. Check allow_mod_camera and the [DRAG-CAMERA] log entries if needed. Input gating passed offline tests. In-game zoom suppression still needs verification.

## Rig compatibility and known limitations

**The tested Ardelia model has no matching independent chest joints.** The former upper-spine fallback moved the shoulders and neck as well. It has been removed. Dragging and automatic previews now skip unsupported rigs.

Other operators and replacement models can have different joint names, hierarchies or skin weights. The runtime cannot add bones or paint weights. Increasing sensitivity or the picking radius cannot fix a missing binding. Compare with Chen in the same viewer before reporting a failure. Include the model and mod version. A single miss is inconclusive.

Chen uses a fixed 1.5× multiplier with no separate slider. Other operators keep the shared settings. In a single-model viewer, adjusting sliders can trigger a brief preview. Toggle it off to use only manual dragging outside the open panel.

## Build and license

Extract **EFF-Pointer-Drag-v6.1.5-source.zip**. Run build.cmd from a VS 2022 x64 Native Tools prompt with Windows SDK installed. The script runs math tests and builds bin/eff.dll. Root-level runtime files mirror the modified files in src in the source archive.

Modified 2026-12-27 for pointer input, picking, rig binding, spring dynamics and author controls. [AGPL-3.0](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES).
