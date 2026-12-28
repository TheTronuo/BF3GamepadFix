# Build and verification (v0.25.0 — Build 1776553)

The 0.25.0 source builds `BF3GamepadFix.asi` and its verification test suite.
Use Windows, MSVC, CMake 3.24 or newer and **Win32/x86**.

All 36 EBX scalar-edit specifications (`109` int32 edits) are compiled directly
into `release_1776553.cpp` — no external `.patched.xor` files or `zlib` are needed.

## Dependencies

Set `BF3_MINHOOK_SOURCE_DIR` to a MinHook source directory containing
`include/MinHook.h`, `src/buffer.c`, `src/hook.c`, `src/trampoline.c` and
`src/hde/hde32.c`. Hashing uses Windows CNG (`bcrypt.lib`).

## Build and test from the repository root

```powershell
cmake -S . -B build-025 -A Win32 `
  -DBF3_MINHOOK_SOURCE_DIR="C:/deps/minhook" `
  -DBF3_GAME_DIR="F:/SteamLibrary/steamapps/common/Battlefield 3"
cmake --build build-025 --config Release
ctest --test-dir build-025 -C Release --output-on-failure
```

The output binary is `build-025/source/Release/BF3GamepadFix.asi`.
