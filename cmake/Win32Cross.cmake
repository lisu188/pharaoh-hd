find_program(CLANGXX NAMES clang++-18 clang++ clang++-20 clang++-19 clang++-17 REQUIRED)
find_program(DLLTOOL NAMES llvm-dlltool-18 llvm-dlltool llvm-dlltool-20 llvm-dlltool-19
                           llvm-dlltool-17 i686-w64-mingw32-dlltool REQUIRED)
find_program(PE_LD NAMES i686-w64-mingw32-ld ld.bfd ld REQUIRED)

set(kernel_lib "${CMAKE_CURRENT_BINARY_DIR}/kernel32.lib")

add_custom_command(OUTPUT "${kernel_lib}"
    COMMAND "${DLLTOOL}" -m i386 -k -d "${CMAKE_CURRENT_SOURCE_DIR}/src/kernel32.def"
            -l "${kernel_lib}"
    DEPENDS src/kernel32.def VERBATIM)

function(add_pharaoh_dll target)
    set(mod_dll "${CMAKE_CURRENT_BINARY_DIR}/${target}.dll")
    set(mod_obj "${CMAKE_CURRENT_BINARY_DIR}/${target}.obj")
    add_custom_command(OUTPUT "${mod_obj}"
        COMMAND "${CLANGXX}" ${ARGN} --target=i686-w64-windows-gnu -march=i686 -std=c++17
                -DPHARAOH_FREESTANDING -Os -ffreestanding -fno-exceptions -fno-rtti
                -fno-asynchronous-unwind-tables -Wall -Wextra -Werror
                -c "${CMAKE_CURRENT_SOURCE_DIR}/src/mod.cpp" -o "${mod_obj}"
        DEPENDS ${game_sources} src/hd_bytes.hpp src/uhd_bytes.hpp VERBATIM)
    add_custom_command(OUTPUT "${mod_dll}"
        COMMAND "${PE_LD}" -m i386pe --dll --entry "_DllMain@12" --no-insert-timestamp
                --image-base 0x10000000 --dynamicbase --nxcompat --exclude-all-symbols
                --disable-auto-import --disable-stdcall-fixup --fatal-warnings
                -o "${mod_dll}" "${mod_obj}" "${kernel_lib}"
        DEPENDS "${mod_obj}" "${kernel_lib}" VERBATIM)
    add_custom_target(${target} ALL DEPENDS "${mod_dll}" SOURCES ${game_sources} src/kernel32.def)
endfunction()

add_pharaoh_dll(PharaohMod)
add_pharaoh_dll(PharaohHD -DPHARAOH_HD)
add_pharaoh_dll(Pharaoh4K -DPHARAOH_HD -DPHARAOH_4K)
