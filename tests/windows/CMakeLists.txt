# Optional Windows 9x test utility. Cross-compile with the same tools as the mod.
cmake_minimum_required(VERSION 3.20)
project(DisplayProbe LANGUAGES NONE)

find_program(CLANGXX NAMES clang++-18 clang++ clang++-20 clang++-19 clang++-17 REQUIRED)
find_program(DLLTOOL NAMES llvm-dlltool-18 llvm-dlltool llvm-dlltool-20 llvm-dlltool-19
                           llvm-dlltool-17 i686-w64-mingw32-dlltool REQUIRED)
find_program(PE_LD NAMES i686-w64-mingw32-ld ld.bfd ld REQUIRED)

function(import_library name)
    string(JOIN "\n" exports ${ARGN})
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}.def"
         CONTENT "LIBRARY ${name}.dll\nEXPORTS\n${exports}\n")
    add_custom_command(OUTPUT "${name}.lib"
        COMMAND "${DLLTOOL}" -m i386 -k -d "${name}.def" -l "${name}.lib"
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${name}.def" VERBATIM)
endfunction()

import_library(KERNEL32 CreateFileA@28 WriteFile@20 GetModuleFileNameA@12 FlushFileBuffers@4
               CloseHandle@4 GetVersionExA@4 GetTickCount@0 Sleep@4 ExitProcess@4)
import_library(USER32 GetSystemMetrics@4 GetForegroundWindow@0 GetClientRect@8 GetDC@4
               ReleaseDC@8 EnumDisplaySettingsA@12 wsprintfA)
import_library(GDI32 GetDeviceCaps@8)

add_custom_command(OUTPUT display.obj
    COMMAND "${CLANGXX}" --target=i686-w64-windows-gnu -march=i486 -std=c++17
            -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables
            -fno-exceptions -fno-rtti -Os -Wall -Wextra -Werror
            -c "${CMAKE_CURRENT_SOURCE_DIR}/display.cpp" -o display.obj
    DEPENDS display.cpp modes.hpp geometry/hd_geometry.h VERBATIM)
add_custom_command(OUTPUT display.exe
    COMMAND "${PE_LD}" -m i386pe --entry "_Start@0" --subsystem windows:4.0
            --major-os-version 4 --minor-os-version 0 --no-insert-timestamp
            --disable-auto-import --disable-stdcall-fixup --fatal-warnings -s
            -o display.exe display.obj KERNEL32.lib USER32.lib GDI32.lib
    DEPENDS display.obj KERNEL32.lib USER32.lib GDI32.lib VERBATIM)
add_custom_target(DisplayProbe ALL DEPENDS display.exe)
