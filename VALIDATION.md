# Validation of Pharaoh HD and PharaohMod

The tested binaries come from the freestanding Linux cross-build. The original game loaded the [4K plug-in on Windows 98 SE](#windows-98-se) and rendered Alexandria at 3840×2160, 800×600 and 3840×2160 again. The [earlier standalone test](#full-game-under-wine) used Wine. The Windows SDK build remains unverified.

## What ran

The PE check validates x86, the DLL entry point, section layout, dynamic base and NX flags, and the five Kernel32 imports used by the cross-build. The QEMU check uses the compiled DLL's actual code and read-only data at their linked addresses. The driver supplies five simulated Windows calls. These record page modes, cache flushes and debug output and can return controlled failures. They do not model Windows loader timing, real memory protection, other mods or thread scheduling.

The driver first supplies the unmodified executable header and complete code section. It verifies that all changed bytes fall in the independent allowlist for the selected DLL. For the gameplay checks, each suite runs twice in a fresh VM, first with stock instructions and then with the DLL corrections. The runner compares each selected original range byte for byte with the input executable before running it. The fixtures prepare synthetic city states and supply return points, drawing and notification handlers and substitutes for unrelated systems. The VM has no network or disk. The tests do not open saves or run the Windows interface.

[Expected traces](tests/expected) record the observations. Files ending in `.fixed.txt` show the corrected runs. Files with the same base name ending in `.txt` show the stock runs. [guards.txt](tests/expected/guards.txt) covers initialization and error handling.

## Display checks without game files

The two C++17 checks read the 16-bit coordinates from the same edit tables the DLLs and copy builders use. They center a 640×480 menu with the shared [geometry helper](tests/windows/geometry/hd_geometry.h) from [Clash4K revision c33d581](https://github.com/lisu188/clash-4k/blob/c33d581a90f3cbacf3eabddde18dc3e7b19cbfbf/src/hd_geometry.h), retained with its [MIT notice](tests/windows/geometry/LICENSE). They verify both monument lists, the Egyptian name panel and the name hit area against that origin.

| Profile | Menu origin | Name panel and hit area | Monument and era lists |
|---|---|---|---|
| Full HD | (640, 300) | (750, 330) | (750, 440) |
| 4K UHD | (1600, 840) | (1710, 870) | (1710, 980) |

The unmodified header has SHA-256 `6e483479b1592c366e4bcb703abdb8580217bb13289a9c10d195359011b5f796`. Each build uses the local copy.

Synthetic driver records exercise the [probe’s mode counter](tests/windows/modes.hpp) with repeated modes, lower resolutions and unrelated color depths. Only a live Windows run can establish which modes a driver and the game actually use.

## Full HD and 4K results

The display suite runs original x86 instructions and each compiled display DLL in isolated QEMU guests. It loads a synthetic map, a sample treasury and population, and verified slices of local SG3 and 555 graphics. It uses the original game routines to traverse the camera grid, clip and draw terrain, draw icons and fonts, render the minimap and panels, and pick city tiles. Each completed frame has a recorded checksum. [Original](tests/expected/display.txt), [Full HD](tests/expected/display.fixed.txt) and [4K](tests/expected/display.4k.txt) traces include the lower modes.

| Check | Original third mode | Full HD third mode | 4K third mode |
|---|---|---|---|
| Startup and settings | 1024×768, 2048 bytes per row | 1920×1080, 3840 bytes per row | 3840×2160, 7680 bytes per row |
| City with panel open | 14×50, 838 pixels wide | 29×71, 1738 pixels wide | 61×143, 3658 pixels wide |
| City with panel collapsed | 16×50, 958 pixels wide | 31×71, 1858 pixels wide | 63×143, 3778 pixels wide |
| City hit tests, open and collapsed | 648 and 744 tile centers | 1967 and 2105 tile centers | 8531 and 8813 tile centers |
| Bottom rows cleared after terrain | 9 | 0 | 0 |
| Untouched pixels at the collapsed arrow | 20 | 0 | 0 |
| Kingdom viewport and origin | 992×622 at (16, 16) | 1184×934 at (368, 16) | 1184×1584 at (1328, 231) |
| Visible Kingdom pixels excluded at right and bottom | 16 on each edge | 0 on both edges | 0 on both edges |
| Senate image origin | (0, 0) | (448, 156) | (1408, 696) |

At 4K, 143 staggered rows exceed the positive range of an x86 signed byte. The two grid setup paths pass a full register to the game. The last row now ends at y=2160. The test framebuffer occupies 16,588,800 bytes, separate from the sprite cache. The test compares repeated sections of the top border to catch a misplaced sidebar lip.

The camera outline on the 111-pixel-high minimap would extend above and below the panel at 4K. The 4K build intersects the outline with the minimap before drawing it. The suite compares the outline pixels in the city and editor at five camera positions, including partial and empty intersections.

The 4K Kingdom viewport leaves 16 source pixels on each axis for the game's pan calculation. The game reserves the final pixel, so the far source origin is (15, 15). Top and bottom margins of 231 and 345 center the map within the usable area. Selecting a smaller mode restores the 16 and 130 pixel margins. The suite checks both the scrolling routine and the independent drawing clamp.

The driver checks resolution changes in both directions. The original fullscreen request loop calls a simulated DirectDraw device. It requests 16-bit surfaces at the selected resolution, then 800×600 and 640×480 on refusal. All three requests can fail. The VM also checks the clip rectangle, pixel count, framebuffer boundaries, the English option label, the adjacent Cancel entry and the guards for missing or changed text, three status hit targets and 47 intermediate sidebar frames in each direction.

The Egyptian name picker originally used (302, 174) for the panel and mouse input in the third mode. Its text follows the centered 640×480 menu. The tests compare the panel and first label coordinates, then pass all 43 button centers through the original hover and click routines. All 40 names reach the text field byte for byte. The two column headings leave it empty and OK returns to the family screen. The panel now starts at (750, 330) in Full HD and (1710, 870) in 4K. The tests also check the coordinates sent to the monument and era lists. These checks cover all three modes and both startup and settings changes.

The test compares every pixel of the Senate background and its margins. It checks a smaller image, the lower portion of the editor panel, both pan limits of the Kingdom map and nine mouse bounds checks at each limit. All three modes in both display profiles retain their last terrain rows, fill the arrow seam and accept the previously excluded edges of the Kingdom map. Testing stops before tool actions and unrelated game logic. The private screenshot contains synthetic terrain and the original UI. The VM omits native Windows presentation and city simulation.

## Windows 98 SE

The test ran Windows 98 SE 4.10.2222 under QEMU 8.2.2 with an emulated Pentium III, 256 MiB of RAM, a standard VGA adapter with 128 MiB of video memory, sound output disabled and no network. The desktop started at 800×600×16. The installed [VMDisp9x driver](https://github.com/JHRobotics/vmdisp9x/tree/v1.2025.0.119) used its QEMU 2D driver and the optional `VM.UHD` mode list. The original game, settings and saves were isolated in a private test disk.

The display probe counted these driver records at both 8 and 16 bits. Neither enumeration reached the cap. The QEMU display arguments were `-vga none -device VGA,vgamem_mb=128,xres=3840,yres=2160` for the first row and the same device with `,edid=off` appended for the second.

| Virtual monitor | Total modes | 640×480, 800×600, 1024×768, 1280×720 and 1920×1080 | 3840×2160 |
|---|---:|---|---|
| QEMU Monitor with EDID | 58 | One per size and depth | Absent at both depths |
| Default Monitor with EDID disabled | 85 | One per size and depth | One per depth |

With the QEMU Monitor, the user interface offered up to 1920×1200 even though the installed INF contained the UHD settings. In Alexandria, the plug-in showed **3840 x 2160 (4K UHD)**. Selecting it produced a 3840×2160 client area for about a second while the screen stayed at 800×600×16. The client then returned to 800×600 and the game continued. The guest capture and the screen measurements agree on the fallback.

The first probe misread the high word of `GetVersion` as build 16384. The revised probe uses [GetVersionExA](https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/nf-sysinfoapi-getversionexa) and reads the low word of the Win9x build field. It recorded 2222, matching Windows System Properties. The display checks are independent of the version field.

All three runs used the [original executable](README.md#supported-executable) with the standalone copy disabled. On the Default Monitor, a fresh copy without `PH4K.ASI` rendered Alexandria at 1024×768. Its third menu choice still read **1024 x 768 resolution** even with 4K available to Windows. The last three rows of both the stock city and display dialog captures were black.

With the same Default Monitor and `PH4K.ASI` present, the third choice read **3840 x 2160 (4K UHD)**. The Windows probe logged the following changes. The times are milliseconds from the start of the probe in the guest. The QEMU captures were taken after the city finished drawing at each size.

| Action | Time (ms) | Windows screen | Game client | City capture |
|---|---:|---|---|---|
| Start the game with the third slot selected | 65,938 | 3840×2160×16 | 3840×2160 | 3840×2160 |
| Select 800×600 in Display options | 410,197 | 800×600×16 | 800×600 | 800×600 |
| Select 4K again | 449,613 | 3840×2160×16 | 3840×2160 | 3840×2160 |

All three city captures showed terrain, the top bar and the sidebar. None had an entirely black row or column. The screen went black while switching back to 4K and then redrew the city. At startup the client reached 3840×2160 at 65,297 ms, 641 ms before the screen did. A client-size event on its own can also occur during a fallback.

The Egyptian name list appeared in the center. One 200 ms click left the previous name selected even with the new row highlighted. Holding the button for about one second selected the new row and **OK** copied that name into the family field. The cause of the missed click remains unresolved. In Alexandria the sidebar collapsed and expanded, the Kingdom map opened and selecting Pwenet near its right edge displayed the city's trade details. At 800×600 the minimap moved the view. Drawing and input were slow under software emulation.

The game exited through **Quit** and restored the 800×600 desktop. After each normal guest shutdown the tested executable and any installed `PH4K.ASI` were byte-identical to their inputs. These tests cover the original game with its Miles loader on this Windows 98 configuration. They leave the standalone executable on Windows, modern Windows, physical graphics hardware, audible sound and general performance unverified.

| File in the Windows test | SHA-256 |
|---|---|
| `mss32.dll` from the game | `c448378207983d6ff44198e04a8cdc02ab3915cc69955397e7e61894de66ee37` |
| `Pharaoh4K.dll` and `PH4K.ASI` | `000a5a1b03b012dd5d7bd6aba30b7a77e3b42adcdaffc515af74e80a560fe510` |
| Revised `display.exe` | `fc8a1620d8cf23805080c1b456b6d0eed870257781447ced14af85ae5ffb94ad` |

## Full game under Wine

In a separate test, the English GOG game ran under 32-bit Wine 9.0 in a QEMU Linux guest with a 3840×2160 Xvfb desktop. The guest used a private profile and no existing saves. An initial run faulted during intro playback with no audio device. Successful runs used silent audio and skipped the intro movies. This leaves movie playback, audible sound and physical display behavior unverified.

The test opened the Alexandria custom mission at 3840×2160, used the in-game Display settings menu to switch to 800×600 and back to 3840×2160, then exited normally. This passed both before and after the menu fix. On the final copy the measured client sizes matched each selection. DirectDraw reported RGB565 at each step. Captures at both sizes had no entirely black rows or columns.

The original 4K run exposed the misplaced Egyptian name panel. The corrected copy changed only 16 bytes across eight menu coordinates. The panel appeared behind the names in the center of the screen. One automated move and click in the same step selected the previously highlighted row in the slow emulator. Moving to a name, waiting for its highlight and then clicking selected that name. OK copied it into the family name field. The cause of the timing behavior on the virtual desktop is unresolved.

## Local copies

Each host tool reads the matching original and exclusively creates a separate file. Automated tests reject an empty, short, oversized or changed input and refuse a second creation. The tests also check that the other resolution's existing file survives every attempt unchanged. The VM compares the entire executable header and code through offset `0x16efff` against the corresponding DLL's output. A separate byte comparison checks the original header and everything following the code.

| Local executable | SHA-256 |
|---|---|
| `PharaohHD.exe` | `14d0835d57aa44fec55d1553b2bbbb888d79896edbfdcec1c5a92df009d8c186` |
| `Pharaoh4K.exe` | `78740a005c9f88688b06b394576f37eca5d45e1f23888b0bc9306376a696666d` |

## Gameplay results

| Test case | Stock | With the DLL |
|---|---|---|
| Survival alone at 1, 5 and 10 years | Loss at each deadline | Win at each deadline |
| Year 4 of 5, unmet population or Culture goal at deadline, invasion defeat | Ongoing, loss, loss | Same outcomes |
| One resident per age, then one annual update | Census 98, housed 99 | Both 99, population goal of 99 succeeds |
| 80 annual updates from 2,000 people | Census 3,455, housed 3,600 | Both 3,600 |
| Ten starting health levels with 10 people per age | Nine census mismatches | All ten agree with residents in homes |
| Clear Land preview crosses A, shrinks to a road, then B is built | Both granaries use slot 1 | Slots 1 and 2, settings change independently |
| Clear Land preview crosses a shipwright or ferry terminal, then shrinks | Next building takes the survivor's slot 1 | New building takes slot 2, original owner keeps slot 1 |
| Preview crosses a Wood Cutter, Hunting Lodge or Reed Gatherer, then shrinks | Active worker count falls from 2 to 0 | All three keep 2 |
| Committed demolition | Slots become reusable and worker counts reset | Same result |
| Queue one ship at each of ten shipwrights and remove each one | Last queue still has one ship | All ten empty, slots 0 and 11 still rejected |
| Income 2,000, wages 1,500, theft 100 and request 600 | Reported +275, actual −425 | Reported and actual −300 after recalculated tribute |
| Four income and seven expense rows, plus tribute | Missing two expense categories | Income 2,621, costs 2,111, cash change +510 |
| Last year's construction 400, current spending 0, 200 or 202 | Advice changes despite score 30 → 33 | Rising throughout |
| No prior construction, operating loss, current spending 0 or 400 | Advice changes despite score 30 → 22 | Falling throughout |
| Zero sentiment, five named causes | 5 incorrect summaries | 0 incorrect |
| Sentiment 0 through 49 with five named causes | 250 incorrect details | 0 incorrect |
| Sentiment 50 through 100 | General advice, then no detail at 100 | Same result |
| Tax cut from 25% to 0% | Old tax complaint at scores 38, 42 and 46 | No complaint at those scores |
| Migration row with six causes per direction, housing limits, rapid arrivals, steady population and war | 17 wrong details, one missing | All 18 clickable rows agree with the summary. The wartime block on arrivals stays non-clickable. |
| 576 combinations of migration, housing and war conditions | 480 incorrect or missing details and 150 incorrect shortcuts | All details and shortcuts match, including the link to the tax report |
| 6,060 religion cases | 648 missing details and 1,722 inconsistent details | No missing or inconsistent details |

The [Clear Land tests](tests/game/orders.c) use the original placement code for granaries and a single building tile for the five additional workplace types. They use the actual road preview, release logic and shipwright and ferry allocators. The queue checks use preallocated storage and the game's own entry and departure routines.

The [Overseer tests](tests/game/advice.c) record the text identifiers chosen by the game for each summary, then run the click handler and check the detail and shortcut. The migration test combines three directions, six causes and both sides of five conditions, including four versus five arrivals and rates of 79 versus 80. The religion test sweeps the fifth god's favor from 0 to 100 against four peers in 60 configurations. The summary counts favor below 30 and above 70. The former detail thresholds were 40 and 60.

The Treasury test intentionally corrects the value used by the existing tribute and Kingdom calculations. It establishes how those calculations react to the corrected total. The original designers' preferred treatment of those costs is unknown.

## Initialization and recovery

The driver checks rejection of a different host, a different timestamp, an unrelated code change, a partially modified image and a first load with a city active. It also checks thread notifications, detach and repeated attach. The original code-section CRC-32 is `3446c8af`.

| DLL | Ranges | Bytes covered | Differing bytes | Pages | Resulting CRC-32 |
|---|---:|---:|---:|---:|---|
| `PharaohMod.dll` | 19 | 223 | 190 | 9 | `61ffb78b` |
| `PharaohHD.dll` | 74 | 1043 | 936 | 24 | `9f11057b` |
| `Pharaoh4K.dll` | 73 | 1231 | 1091 | 25 | `0e2af515` |

The driver simulates one failed acquisition or restoration at each step, covering 18 failure cases for the gameplay DLL, [48 for Full HD](tests/expected/guards.hd.txt) and [50 for 4K](tests/expected/guards.4k.txt). Each profile also encounters a failed first cache flush. Each returned failure with the entire original header and code region intact and the per-page modes restored. Multiple simultaneous or persistent OS failures are outside this result.

## Reproduction

The commands are in [README.md](README.md). The reference toolchain used CMake 3.28.3, Ninja 1.11.1, Clang and LLVM 18.1.3, GNU binutils 2.42, GCC 13.3.0, Python 3.12.3 and QEMU 8.2.2. The VM fixture checks the specific cross-link layout before execution. Native Windows toolchains can use another layout.

For a live Windows check, use a fresh city and a separate save. Confirm the startup debug message if using a DLL. In each display profile, select the third resolution, scroll to the edges, toggle the sidebar, inspect a Kingdom city near the right border and switch modes twice. Confirm the operating system actually presents 3840×2160 or 1920×1080, as appropriate. Set a distinct order on a granary, preview clearing a road and part of the granary, shrink back to the road and release. Build a second granary and change its order. The first order should stay unchanged. Compare the Treasury rows against the expense total after the year changes. A custom mission with only Survival enabled should remain ongoing before its deadline and win at the deadline if no defeat condition applies.
