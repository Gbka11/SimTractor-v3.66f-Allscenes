# allscenes.asi - the whole map visible at once (SimTractor 3.5, V3.66f)

*Polski: [README_PL.md](README_PL.md)*

The original game splits the map into scenes (x_2 ... x_13) and draws only the one you are in, so distant farms, buildings and terrain are missing (dark "chasms" on the horizon). `allscenes.asi` adds the renderable objects of all the other map scenes to the current one, so the whole map is visible at once.

## Requirements
* SimTractor 3.5, version **V3.66f** (32-bit).
* The ASI loader for SimTractor V3.66f (separate download: https://github.com/Gbka11/ASI-loader-for-SimTractor-V3.66f).

## Installation
Put `allscenes.asi` (and optionally `allscenes.ini`) into the `mods` folder next to `SimTractor.exe`. To uninstall, delete the files.

## Use
Works automatically. **Ctrl+Alt+A** turns it on/off (the hotkey is rebindable; `Toggle=0` removes it). The log is `mods\allscenes.log`.
When you go through a gate/door and the game changes scene, the mod waits a moment (`DelayMs`) and adds the objects again.

## Settings (`allscenes.ini`)
No inline comments after values; comments only on their own lines starting with `;`.
* `Enabled`, `AutoStart` - mod on / active at start.
* `InjectWhat` - 1 = renderable objects only (recommended); 2 = all objects including scripts (risky, experimental).
* `DelayMs` - wait time after a scene change.
* `FarPlane` - draw distance of the camera in metres (0 = do not change). Raise it if far terrain is cut off.
* `[Keys]` - virtual-key code (decimal) and the Ctrl/Alt requirements. Please avoid F1-F12: the game uses them.

## Notes
* Drawing the whole map costs performance. If the frame rate drops, switch the mod off with the hotkey or set `AutoStart=0`.
* Only the visible geometry is added; the game logic of other scenes is not started (with `InjectWhat=1`).
* The mod only reads the keyboard; it does not simulate input. Parts of the engine interface are inferred and checked at run time; on repeated errors the mod disables itself (see `allscenes.log`).
* Works together with `freecam.asi` and `skyfix.asi` (separate mods).

## Building from source
In the *x86 Native Tools Command Prompt for VS*: `build.bat` or

    cl /nologo /LD /O2 /MT /EHa allscenes.cpp /Fe:allscenes.asi user32.lib

## Changelog
* **1.1.0** - first public release: English code and docs.

## Author / support
Sponge (Gbka). MIT license. Tips are welcome but never required: https://ko-fi.com/gbka1
