# Pharaoh HD and PharaohMod

This C++17 project targets **Pharaoh Gold 2.1.0.0, English GOG, 32-bit Windows**. It provides a native 1920×1080 display mode and eight gameplay fixes. Each build uses the same fixed set of verified game addresses.

## Playing in HD

Open `PharaohHD.exe` in the game directory if you already created the separate copy. In the city, open **Options → Display options**, choose **Full screen**, then **1920 x 1080 (Full HD)**. This replaces the third resolution slot. A saved selection of 1024×768 already selects that slot. 640×480 and 800×600 remain available. DirectDraw can drop back to those modes if the driver declines a 16-bit display request.

| Choose one | Use |
|---|---|
| `PharaohHD.exe` | Separate local copy created by `PharaohHDCopy`. Launch directly without a mod loader. |
| `PharaohHD.dll` | HD and the same eight gameplay fixes, applied to the original game at startup. |
| `PharaohMod.dll` | The gameplay fixes alone, keeping the original resolutions. |

The HD view keeps the artwork at its original scale. The city spans 29 tile columns with the sidebar open and 31 with it collapsed, up from 14 and 16. The renderer uses 71 staggered rows. The new positions for Db, Pop and the date include their mouse targets. The sidebar, sliding panels, editor and top bar reuse the installed artwork. The fixed 1024×768 backgrounds are centered. A centered 1184×934 window on the 1200×1600 Kingdom map preserves panning. Mouse input includes the last visible row and column.

### Create a local copy

Build the project using one of the methods below. Run the host tool with the game directory as its working directory. It only accepts the matching `Pharaoh.exe`. It creates `PharaohHD.exe` exclusively, verifies it by reading it back, and refuses to overwrite an existing file. If creating a new version, move the previous copy somewhere safe first. Keep copies of the game executable private.

```powershell
$tool = (Resolve-Path .\build\Release\PharaohHDCopy.exe).Path
Set-Location 'C:\Program Files (x86)\GOG Galaxy\Games\Pharaoh Gold'
& $tool
```

```bash
tool="$PWD/build/PharaohHDCopy"
game='/mnt/c/Program Files (x86)/GOG Galaxy/Games/Pharaoh Gold'
(cd "$game" && "$tool")
```

The local copy uses the same assets, settings and saves as the original installation. Start `Pharaoh.exe` to play the original version. Neither the builder nor the DLL modifies existing saves. Normal gameplay can persist changes to city state, so use a separate save when first trying the mod. Existing census drift and already overwritten orders cannot be reconstructed.

### DLL use

Use an existing, trusted 32-bit mod loader that loads one DLL synchronously at startup, before display initialization or city logic. Copying a DLL next to the game alone has no effect. No loader is included. Each DLL initializes on process attach, without an exported setup routine. Avoid combining the DLLs with one another or with the HD copy.

Windows debug output reports `PharaohHD: 1920 x 1080 mode and eight gameplay fixes available.` or `PharaohMod: eight gameplay fixes active.` A rejected or failed initialization returns false. If rollback is incomplete, close the game. Disable the DLL in your loader and restart to remove its changes. Unloading the DLL mid-session leaves the changes active until exit. The game has no callbacks into the DLL.

### Supported executable

The reference `Pharaoh.exe` is 2,142,208 bytes. Its SHA-256 is

```text
b21b7d719491bb45dfb324ba95231a5b0960ab25fea1bf3fb21da65da7eca662
```

You can check the original file in PowerShell with `Get-FileHash -Algorithm SHA256 .\Pharaoh.exe`. A matching version number alone is insufficient. Other releases, widescreen modifications and loaders that change executable code before this mod loads may fail the checks.

At startup each DLL checks the main module, PE headers, the loaded code section and each edit range. The first application also requires the active city index to be zero. The DLL records page access before writing, verifies the result, flushes the instruction cache and restores page access. If verification, flushing or restoration fails it attempts to restore the saved bytes. Repeated OS failures can prevent recovery. Reattaching to a fully corrected image makes no further writes.

## Gameplay fixes

| Area | Correction |
|---|---|
| Survival | A mission with only a Survival objective can win at the deadline. Additional goals and defeat checks still apply. |
| Census | Residents ageing out at 99 count once in annual deaths. The age table no longer deducts them a second time. |
| Granary orders | Dragging Clear Land over a granary and then shrinking the selection keeps its order slot reserved. Demolishing the granary still releases it. |
| Treasury | Last year's expenses include Theft and Requests and Festivals. The game uses the corrected total when calculating tribute and the Kingdom rating. |
| Prosperity | Advice uses last year's construction spending consistently with the rating calculation. |
| Sentiment summary | At a score of zero, the Chief Overseer names the correct cause. |
| Sentiment details | Scores below 50 use the correct explanation for each of the five causes. With no specific cause, the panel uses general advice. |
| Sentiment recovery | The simulation clears the previous cause when no negative contribution remains. |

**Balance effect.** The Treasury change fixes the shared annual expense calculation. This can change actual tribute and Kingdom outcomes. In the combined theft and request test, tribute fell from 225 to 100 and Kingdom closed at 49 instead of 50. The separate Prosperity scoring formula is unchanged. See [the validation notes](VALIDATION.md) for before-and-after results.

## Build for Windows

Use CMake 3.20 or newer with a Visual Studio C++ toolchain and the Windows SDK. Configure for Win32 even on a 64-bit PC.

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
```

The Visual Studio outputs are `build\Release\PharaohHD.dll`, `PharaohMod.dll` and `PharaohHDCopy.exe`. The project selects the static MSVC runtime.

## Cross-build and test on Linux or WSL

The tested build uses CMake, Ninja, a host C++ compiler, Clang 18, `llvm-dlltool-18` and GNU binutils with the `i386pe` linker target. The build needs no game files. Python 3.8 or newer enables the default DLL layout test. To build without Python, configure with `-DBUILD_TESTING=OFF`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

This produces both Windows DLLs and the Linux `build/PharaohHDCopy` tool. To run the original and corrected game routines too, point CMake at the local game directory. These tests also use `gcc -m32` for freestanding code, GNU assembler and linker, and `qemu-system-i386`.

```bash
game='/mnt/c/Program Files (x86)/GOG Galaxy/Games/Pharaoh Gold'
cmake -S . -B build -DPHARAOH_GAME_DIR="$game"
cmake --build build
ctest --test-dir build -V
```

With a game directory, CTest runs five checks for the DLLs, the generated HD table and both game profiles. Without it, only the two PE layout checks run. The QEMU tests read four local game files and selected graphics ranges. They create private temporary files and remove them on exit. Game data, executable copies and saves are excluded from this repository.

## Implementation and test image

`src/profile.hpp` merges the edit lists at compile time. `src/hd.s` contains the annotated display changes. The checked-in `src/hd_bytes.hpp` lets both Windows and WSL build without game files or an assembler. To regenerate after changing the assembly, run `python3 -B tools/assemble_hd.py --game "$game" --write` with GNU binutils. Omit `--write` to verify the generated table.

To capture an unscaled BMP of the deterministic test map with the original x86 terrain, font and panel renderers, choose an unused output name.

```bash
python3 -B tests/run.py --hd --game "$game" --dll build/PharaohHD.dll \
  --copy-tool build/PharaohHDCopy --capture build/hd-check.bmp
```

[Validation and limitations](VALIDATION.md) describe what the VM executes and which Windows behavior remains untested.
