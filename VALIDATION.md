# Validation of Pharaoh HD and PharaohMod

The tested build is the freestanding Linux cross-build. The Windows SDK build and full Windows game session remain unverified.

## What ran

The PE check validates x86, the DLL entry point, section layout, dynamic base and NX flags, and the five Kernel32 imports used by the cross-build. The QEMU check uses the compiled DLL's actual code and read-only data at their linked addresses. The driver supplies five simulated Windows calls. These record page modes, cache flushes and debug output and can return controlled failures. They do not model Windows loader timing, real memory protection, other mods or thread scheduling.

The driver first supplies the unmodified executable header and complete code section. It verifies that all changed bytes fall in the independent allowlist for the selected DLL. For the gameplay checks, each suite runs twice in a fresh VM, first with stock instructions and then with the DLL corrections. The runner compares each selected original range byte for byte with the input executable before running it. The fixtures prepare synthetic city states and supply return points, drawing and notification handlers and substitutes for unrelated systems. The VM has no network or disk. The tests do not open saves or run the Windows interface.

[Expected traces](tests/expected) record the observations. Files ending in `.fixed.txt` show the corrected runs. Files with the same base name ending in `.txt` show the stock runs. [guards.txt](tests/expected/guards.txt) covers initialization and error handling.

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

The test compares every pixel of the Senate background and its margins. It checks a smaller image, the lower portion of the editor panel, both pan limits of the Kingdom map and nine mouse bounds checks at each limit. All three modes in both display profiles retain their last terrain rows, fill the arrow seam and accept the previously excluded edges of the Kingdom map. Testing stops before tool actions and unrelated game logic. The private screenshot contains synthetic terrain and the original UI. The VM omits native Windows presentation and city simulation.

## Local copies

Each host tool reads the matching original and exclusively creates a separate file. Automated tests reject an empty, short, oversized or changed input and refuse a second creation. The tests also check that the other resolution's existing file survives every attempt unchanged. The VM compares the entire executable header and code through offset `0x16efff` against the corresponding DLL's output. A separate byte comparison checks the original header and everything following the code.

| Local executable | SHA-256 |
|---|---|
| `PharaohHD.exe` | `cdf2a5dfce07e2831e49358bb482cfa23f51f4cc59c353fc72404ba0eeb6647e` |
| `Pharaoh4K.exe` | `ed4146cacaf800bdcea5f92a0a72783b7bf9746e6e6af1118cb8d29a8b031edd` |

## Gameplay results

| Test case | Stock | With the DLL |
|---|---|---|
| Survival alone at 1, 5 and 10 years | Loss at each deadline | Win at each deadline |
| Year 4 of 5, unmet population or Culture goal at deadline, invasion defeat | Ongoing, loss, loss | Same outcomes |
| One resident per age, then one annual update | Census 98, housed 99 | Both 99, population goal of 99 succeeds |
| 80 annual updates from 2,000 people | Census 3,455, housed 3,600 | Both 3,600 |
| Ten starting health levels with 10 people per age | Nine census mismatches | All ten agree with residents in homes |
| Clear Land preview crosses A, shrinks to a road, then B is built | Both granaries use slot 1 | Slots 1 and 2, settings change independently |
| Committed demolition of A | B can reuse slot 1 | Same result |
| Income 2,000, wages 1,500, theft 100 and request 600 | Reported +275, actual −425 | Reported and actual −300 after recalculated tribute |
| Four income and seven expense rows, plus tribute | Missing two expense categories | Income 2,621, costs 2,111, cash change +510 |
| Last year's construction 400, current spending 0, 200 or 202 | Advice changes despite score 30 → 33 | Rising throughout |
| No prior construction, operating loss, current spending 0 or 400 | Advice changes despite score 30 → 22 | Falling throughout |
| Zero sentiment, five named causes | 5 incorrect summaries | 0 incorrect |
| Sentiment 0 through 49 with five named causes | 250 incorrect details | 0 incorrect |
| Sentiment 50 through 100 | General advice, then no detail at 100 | Same result |
| Tax cut from 25% to 0% | Old tax complaint at scores 38, 42 and 46 | No complaint at those scores |

The Treasury test intentionally corrects the value used by the existing tribute and Kingdom calculations. It establishes how those calculations react to the corrected total. The original designers' preferred treatment of those costs is unknown.

## Initialization and recovery

The driver checks rejection of a different host, a different timestamp, an unrelated code change, a partially modified image and a first load with a city active. It also checks thread notifications, detach and repeated attach. The original code-section CRC-32 is `3446c8af`.

| DLL | Ranges | Bytes covered | Differing bytes | Pages | Resulting CRC-32 |
|---|---:|---:|---:|---:|---|
| `PharaohMod.dll` | 9 | 163 | 137 | 8 | `643aafaf` |
| `PharaohHD.dll` | 56 | 967 | 869 | 20 | `a2781e2a` |
| `Pharaoh4K.dll` | 55 | 1155 | 1022 | 21 | `ea43ab75` |

The driver simulates one failed acquisition or restoration at each step, covering 16 failure cases for the gameplay DLL, [40 for Full HD](tests/expected/guards.hd.txt) and [42 for 4K](tests/expected/guards.4k.txt). Each profile also encounters a failed first cache flush. Each returned failure with the entire original header and code region intact and the per-page modes restored. Multiple simultaneous or persistent OS failures are outside this result.

## Reproduction

The commands are in [README.md](README.md). The reference toolchain used CMake 3.28.3, Ninja 1.11.1, Clang and LLVM 18.1.3, GNU binutils 2.42, GCC 13.3.0, Python 3.12.3 and QEMU 8.2.2. The VM fixture checks the specific cross-link layout before execution. Native Windows toolchains can use another layout.

For a live Windows check, use a fresh city and a separate save. Confirm the startup debug message if using a DLL. In each display profile, select the third resolution, scroll to the edges, toggle the sidebar, inspect a Kingdom city near the right border and switch modes twice. Confirm the operating system actually presents 3840×2160 or 1920×1080, as appropriate. Set a distinct order on a granary, preview clearing a road and part of the granary, shrink back to the road and release. Build a second granary and change its order. The first order should stay unchanged. Compare the Treasury rows against the expense total after the year changes. A custom mission with only Survival enabled should remain ongoing before its deadline and win at the deadline if no defeat condition applies.
