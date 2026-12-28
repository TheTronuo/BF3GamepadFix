# Architecture (v0.25.0 — Battlefield 3 Build 1776553)

The runtime ASI (`BF3GamepadFix.asi`) applies all campaign controller bindings,
mission/tooltip routing, dynamic Xbox 360 / PS3 button prompts, and optional
high-resolution UI scaling strictly in memory without modifying game archives on
disk.

## Deterministic Post-Unpack Startup

On Steam and EA App build `1776553` (December 10, 2026), `bf3.exe` remains a
32-bit x86 executable (`ImageBase = 0x00400000`, `SizeOfImage = 34119680`,
`TimeDateStamp = 0x6B073CB0`) whose `.text` section is unpacked in memory at
launch, and `Engine.BuildInfo_Win32_Retail_dll.dll` is no longer shipped on disk.

`asi.cpp` validates the PE header in `InitializeASI()`, pins the ASI module, and
arms lightweight stack-safe bootstrap hooks on `LoadLibraryA/ExA/W` (catching
the engine's early `Engine.BuildInfo_Win32_retail_dll.dll` probe right after
unpacking) with a `CreateFileW` guard before `Data\cas.cat` / `layout.toc` /
`initfs_Win32` open. Initialization executes synchronously on the engine thread
before any `Data/cas_*.cas` slice is read.

## In-Memory CAS EBX Overlay & SHA-1 Remapping

In build `1776553`, EA consolidated `Update/Patch/Data/` directly into `Data/`
(`Data/cas.cat`, `Data/cas_01.cas`..`Data/cas_10.cas`, `Data/Win32/**/*.sb`).

- `release_1776553.cpp` pins all 36 uncompressed EBX resources (6 console
  `venice*inputconcepts` maps with QTEs, 14 `settings_win32` configurations, and
  16 campaign/vehicle tooltip logic partitions = 109 `int32` `ScalarEdit`s),
  along with 10 CAS archive sizes and 17 SuperBundle/catalog SHA-256 digests.
- At startup, `resource_memory.cpp` reads those 36 stock slices from
  `Data/cas_01..10.cas`, verifies their `SHA-256`, `SHA-1`, and all 109 `before`
  values, applies the 109 `after` values in memory, and verifies the resulting
  `patched_sha256` and `patched_sha1` — eliminating embedded `.patched.xor`
  files and `zlib` repacking.
- `resource_overlay.cpp` hooks the `KERNEL32!ReadFile` IAT slot (`RVA 0x1FBD654`)
  restricted to the verified synchronous CAS reader call site, overlaying reads
  in memory while `hooks.cpp` remaps only the 36 whitelisted `SHA-1` digests back
  to their catalog identities.

## Unified GFx Prompt Presentation & Native Pad Labels

- `hooks.cpp` detours the button-text formatter (`RVA 0x005EA690`), selecting
  the active `PadInputActionData` (`0x01FD8408..0x01FD840A`) and formatting the
  native GFx frame name via the engine's string constructor (`RVA 0x000021F3`).
- `prompt_hook.cpp` detours the GFx memory-file constructor (`RVA 0x01410120`)
  for **both** `PromptStyle=Xbox360` and `PromptStyle=PS3`. When the engine
  passes the decompressed stock `ui/assets/actionscriptlibrary` (`662,290` bytes,
  verified by full `SHA-256`), `prompt_movie.cpp` builds and caches an immutable
  verified copy with the 4 local widget platform assignments (`xenon` or `ps3`,
  preserving Xbox physical QTE button IDs and keeping global UI platform `win32`).

## Optional High-Resolution UI Scaling (`UIScalingFix=1`)

- `ui_scaling.cpp` applies 10 byte-guarded viewport and HUD constants for
  resolutions above 720p.
- `hud_layout.cpp` installs 2 in-module MinHook trampolines (`0x00630610` for 3D
  nametags and `0x00F9849F` for the command wheel) instead of writing shellcode
  into executable padding caves.
