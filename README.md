# Pharaoh HD and PharaohMod

This C++17 mod adds **3840×2160 (4K UHD)** and **1920×1080 (Full HD)** to English GOG Pharaoh Gold 2.1.0.0 for 32-bit Windows. Both versions include [the same gameplay fixes](#gameplay-fixes). You need your own [matching game installation](#supported-executable).

## Playing in 4K or Full HD

For 4K you can also [load the mod from the original executable](#4k-plug-in-for-the-original-game). Use only one installation method at a time.

1. [Build](#build-for-windows) the tools and [create a local copy](#create-a-local-copy) if you do not already have one.
2. Launch **`Pharaoh4K.exe`** for 4K or **`PharaohHD.exe`** for Full HD from the game directory.
3. In a city, open **Options → Display settings**. If the first button says **Full screen**, use it to enter fullscreen mode. If it says **Windowed screen**, you are already in fullscreen mode.
4. In **Display options**, choose **3840 x 2160 (4K UHD)** or **1920 x 1080 (Full HD)**, depending on the copy you launched. A saved selection of 1024×768 already uses this slot.

| Resolution | Copy tool | Launch directly | Optional DLL for the original game |
|---|---|---|---|
| 3840×2160 | `Pharaoh4KCopy` | `Pharaoh4K.exe` | `Pharaoh4K.dll` |
| 1920×1080 | `PharaohHDCopy` | `PharaohHD.exe` | `PharaohHD.dll` |
| Original modes | — | `Pharaoh.exe` | `PharaohMod.dll` for gameplay fixes only |

Both copies can coexist. Each maps the third resolution slot to its own size, so close the game and start the other copy to switch between 4K and Full HD. Both retain 640×480 and 800×600. DirectDraw can fall back to those modes if the driver declines a 16-bit display request.

The game draws more of the city at the original artwork scale. Text and controls stay at their native pixel size and can look small on a high-density screen. In 4K, the city spans 61 tile columns with the sidebar open and 63 with it collapsed, over 143 staggered rows. Full HD uses 29 or 31 columns and 71 rows. The Db, Pop and date indicators move with their mouse targets. The sidebar, sliding panels, editor and top bar reuse the installed artwork.

The mod centers fixed 1024×768 backgrounds and aligns the Egyptian name picker, its mouse targets and both monument lists with their menus. The 1200×1600 Kingdom map remains pannable inside a 1184×1584 viewport in 4K or a 1184×934 viewport in Full HD. Mouse input includes the last visible row and column.

### Create a local copy

Run the tool from your build with the game directory as its working directory. The examples create `Pharaoh4K.exe`. To create `PharaohHD.exe` instead, substitute `PharaohHDCopy` for `Pharaoh4KCopy` in the tool path.

Each tool reads the matching original `Pharaoh.exe`, creates a separate file and verifies it by reading it back. It refuses to overwrite an existing output. Move an older copy of that resolution somewhere safe before rebuilding it. Keep game executables private.

```powershell
$tool = (Resolve-Path .\build\Release\Pharaoh4KCopy.exe).Path
Set-Location 'C:\Program Files (x86)\GOG Galaxy\Games\Pharaoh Gold'
& $tool
```

```bash
tool="$PWD/build/Pharaoh4KCopy"
game='/mnt/c/Program Files (x86)/GOG Galaxy/Games/Pharaoh Gold'
(cd "$game" && "$tool")
```

The local copy uses the same assets, settings and saves as the original installation. Start `Pharaoh.exe` to play the original version. Neither the builder nor the DLL modifies existing saves. Normal gameplay can persist changes to city state, so use a separate save when first trying the mod. The fixes prevent new damage. They cannot reconstruct missing residents, overwritten orders or shared records in an existing save.

### 4K plug-in for the original game

The English GOG installation includes the Miles Sound System. On the [tested version](#supported-executable), Miles loads `PH4K.ASI` from the game directory at startup. This file is a byte-for-byte copy of `Pharaoh4K.dll` with the plug-in extension. It uses the game's own loader. It requires no injector, replacement sound library or change to `Pharaoh.exe` on disk.

1. Close the game and check the original executable hash below. Use a private copy of the game directory for your first test.
2. After [configuring the build](#build-for-windows), run `cmake --build build --config Release --target Pharaoh4KPlugin`. The output is `build\Release\plugin\PH4K.ASI` with Visual Studio or `build/plugin/PH4K.ASI` with the Linux cross-build. The target checks that the two files are identical.
3. Copy only `PH4K.ASI` next to `Pharaoh.exe`. Stop if that name is already in use. Leave `mss32.dll`, `MP3DEC.ASI` and all existing plug-ins in place.
4. Start `Pharaoh.exe` directly. In a city, open **Options → Display settings**. The third choice should read **3840 x 2160 (4K UHD)**. If it still reads **1024 x 768**, close the game and check the version and plug-in location.
5. Select 4K in fullscreen mode. The menu label confirms the mod loaded. Verify that the screen actually changes resolution, since DirectDraw can fall back to a smaller mode.

To disable the mod, quit the game, move just `PH4K.ASI` out of the game directory and restart `Pharaoh.exe`. Do this before using a modified executable or another mod loader. Settings and saves remain in the game directory.

On the [Windows 98 SE test VM](VALIDATION.md#windows-98-se), the original game with `PH4K.ASI` displayed Alexandria at **3840×2160**, switched to 800×600 and returned to 3840×2160. The virtual monitor mattered. With EDID enabled Windows listed 58 modes and the city stayed at 800×600. With EDID disabled Windows listed 85 modes, including 3840×2160 at 16 bits. These results apply to the tested virtual adapter and driver.

### Other DLL loaders

For a file with the `.dll` extension, use an existing, trusted 32-bit mod loader that loads one DLL synchronously at startup before opening a city. Placing a plain DLL next to the game has no effect. No separate loader is included. Each DLL initializes on process attach, without an exported setup routine. Avoid combining the DLLs with one another or with either modified executable.

Windows debug output identifies the active DLL and mode. For example, the 4K build reports `Pharaoh4K: 3840 x 2160 mode and gameplay fixes available.` A rejected or failed initialization returns false. If rollback is incomplete, close the game. Disable the DLL in your loader and restart to remove its changes. Unloading the DLL mid-session leaves the changes active until exit. The game has no callbacks into the DLL.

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
| Shipwrights and ferry terminals | Shrinking a Clear Land selection keeps each surviving building's record reserved, so the next building gets its own. |
| Gatherers | Previewing Clear Land preserves the count of workers away from a Wood Cutter, Hunting Lodge or Reed Gatherer. |
| Ship repairs | Ships can leave the tenth shipwright's queue. The original departure check rejected the last valid slot. |
| Treasury | Last year's expenses include Theft and Requests and Festivals. The game uses the corrected total when calculating tribute and the Kingdom rating. |
| Prosperity | Advice uses last year's construction spending consistently with the rating calculation. |
| Sentiment summary | At a score of zero, the Chief Overseer names the correct cause. |
| Sentiment details | Scores below 50 use the correct explanation for each of the five causes. With no specific cause, the panel uses general advice. |
| Sentiment recovery | The simulation clears the previous cause when no negative contribution remains. |
| Migration advice | The Chief Overseer explains arrivals, departures and steady population consistently with the summary. High taxes link to the same report as tax advice. |
| Religion advice | The detail panel uses the same favor thresholds as the summary and shows advice for three, four or five happy gods. |

**Balance effect.** The Treasury change fixes the shared annual expense calculation. This can change actual tribute and Kingdom outcomes. In the combined theft and request test, tribute fell from 225 to 100 and Kingdom closed at 49 instead of 50. The separate Prosperity scoring formula is unchanged. See [the validation notes](VALIDATION.md) for before-and-after results.

## Build for Windows

Use CMake 3.20 or newer with a Visual Studio C++ toolchain and the Windows SDK. Configure for Win32 even on a 64-bit PC.

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Visual Studio places both copy tools and all three DLLs in `build\Release`. The project selects the static MSVC runtime.

## Cross-build and test on Linux or WSL

The tested build uses CMake, Ninja, a host C++ compiler, Clang 18, `llvm-dlltool-18` and GNU binutils with the `i386pe` linker target. The build needs no game files. Python 3.8 or newer enables the default DLL layout test. To build without Python, configure with `-DBUILD_TESTING=OFF`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

This produces the three Windows DLLs and the Linux tools `build/Pharaoh4KCopy` and `build/PharaohHDCopy`. To run the original and corrected game routines too, point CMake at the local game directory. These tests also use `gcc -m32` for freestanding code, GNU assembler and linker, and `qemu-system-i386`.

```bash
game='/mnt/c/Program Files (x86)/GOG Galaxy/Games/Pharaoh Gold'
cmake -S . -B build -DPHARAOH_GAME_DIR="$game"
cmake --build build
ctest --test-dir build -V
```

With a game directory, CTest runs ten checks. Six work without game data. They check the three DLL layouts, the menu coordinates in both display profiles and the display probe’s mode counts and build numbers. They also build and compare the 4K plug-in. The QEMU tests read four local game files and selected graphics ranges. They create private temporary files and remove them on exit. Game data, executable copies and saves are excluded from this repository.

### Measuring the display on Windows

The optional [display probe](tests/windows) measures the Windows desktop and the foreground window in a private x86 test VM. Build it separately with the cross-build tools above.

```bash
cmake -S tests/windows -B build/probe -G Ninja
cmake --build build/probe
```

Copy `build/probe/display.exe` to an empty writable guest directory and run it once before launching the game. It creates `HDTEST.LOG` beside itself and refuses to overwrite a previous report. It samples every half second and stops after 160 geometry changes, about an hour, or guest shutdown. It records no window titles or input.

The report counts 8-bit and 16-bit driver modes from 640×480 through 3840×2160 at six selected sizes. Counts include refresh-rate variants. A capped scan marks the counts as partial. An advertised mode alone cannot prove a game used it. Check the screen dimensions, bit depth and foreground client size during gameplay against an actual VM capture. The probe does not query DirectDraw pixel masks.

The probe uses `GetVersionExA` and reads the low word of the build number on Windows 9x. The version comes from the compatibility API and can differ from the installed system on newer Windows releases.

## Implementation and test image

`src/profile.hpp` merges the edit lists at compile time. `src/hd.s` contains the annotated display changes. The generated headers `src/hd_bytes.hpp` and `src/uhd_bytes.hpp` let both Windows and WSL build without game files or an assembler. To regenerate after changing the assembly, run `python3 -B tools/assemble_hd.py --game "$game" --write` with GNU binutils. Omit `--write` to verify both generated tables.

To capture an unscaled BMP of the deterministic test map with the original x86 terrain, font and panel renderers, choose an unused output name.

```bash
python3 -B tests/run.py --4k --game "$game" --dll build/Pharaoh4K.dll \
  --copy-tool build/Pharaoh4KCopy --capture build/4k-check.bmp

python3 -B tests/run.py --hd --game "$game" --dll build/PharaohHD.dll \
  --copy-tool build/PharaohHDCopy --capture build/hd-check.bmp
```

[Validation and limitations](VALIDATION.md) describe what the VM executes and which Windows behavior remains untested.
