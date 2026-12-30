#include "profile.hpp"
#include "crc32.hpp"
#include "win32.hpp"

namespace pharaoh {
namespace {

Byte *at(Word va) { return reinterpret_cast<Byte *>(va); }

Word readWord(Word va) {
    const Byte *p = at(va);
    return p[0] | Word(p[1]) << 8 | Word(p[2]) << 16 | Word(p[3]) << 24;
}

bool isPharaoh() {
    // All header checks read within the first mapped page. This build has no
    // relocation table and its only executable section begins at RVA 1000h.
    if (GetModuleHandleA(nullptr) != reinterpret_cast<HMODULE>(imageBase))
        return false;
    constexpr Word pe = imageBase + 0xf8;
    constexpr Word optional = pe + 24;
    constexpr Word section = optional + 224;
    return (readWord(imageBase) & 0xffff) == 0x5a4d && readWord(imageBase + 0x3c) == 0xf8 &&
           readWord(pe) == 0x4550 && readWord(pe + 4) == 0x0004014c &&
           readWord(pe + 8) == 0x39aa9665 && readWord(pe + 20) == 0x010f00e0 &&
           (readWord(optional) & 0xffff) == 0x10b && readWord(optional + 16) == 0x162fea &&
           readWord(optional + 28) == imageBase && readWord(optional + 56) == 0xe6d000 &&
           readWord(section) == 0x7865742e && readWord(section + 4) == 't' &&
           readWord(section + 8) == textSize &&
           readWord(section + 12) == textVA - imageBase &&
           readWord(section + 36) == 0x60000020;
}

bool hasCorrections() {
    for (const auto &edit : profile::edits)
        for (Word i = 0; i < edit.length; ++i)
            if (at(edit.address)[i] != edit.code[i])
                return false;
    return true;
}

struct Page {
    Word start;
    DWORD protection;
    bool writable;
};

struct CityCode {
    Page pages[profile::editCount];
    Word count = 0;
    Byte original[profile::editBytes];

    // Acquire every affected page before making any changes. Several edits can
    // share a page. Record and restore each original protection once.
    bool prepare() {
        for (const auto &edit : profile::edits) {
            const Word page = pageOf(edit.address);
            if (count && pages[count - 1].start == page)
                continue;
            DWORD previous;
            if (!VirtualProtect(at(page), pageSize, PAGE_READWRITE, &previous))
                return false;
            pages[count++] = {page, previous, true};
        }
        return true;
    }

    bool restoreAccess() {
        bool ok = true;
        for (Word i = 0; i < count; ++i) {
            auto &page = pages[i];
            DWORD ignored;
            if (page.writable) {
                if (VirtualProtect(at(page.start), pageSize, page.protection, &ignored))
                    page.writable = false;
                else
                    ok = false;
            }
        }
        return ok;
    }

    bool flush() const {
        return FlushInstructionCache(GetCurrentProcess(), at(textVA), textSize) != 0;
    }

    bool rollback() {
        // On a partial protection-restore failure, reacquire the previously
        // restored pages first. Never write through an RX mapping.
        for (Word i = 0; i < count; ++i) {
            auto &page = pages[i];
            DWORD previous;
            if (!page.writable) {
                if (!VirtualProtect(at(page.start), pageSize, PAGE_READWRITE, &previous)) {
                    restoreAccess();
                    return false;
                }
                page.writable = true;
            }
        }
        Word pos = 0;
        for (const auto &edit : profile::edits)
            for (Word i = 0; i < edit.length; ++i)
                at(edit.address)[i] = original[pos++];
        const bool flushed = flush();
        const bool restored = restoreAccess();
        return flushed && restored && crc32(at(textVA), textSize) == stockTextCrc;
    }

    bool apply() {
        if (!prepare()) {
            // Only entries that failed the first restoration remain writable.
            const bool restored = restoreAccess();
            if (!restored && !restoreAccess())
                OutputDebugStringA("PharaohMod: could not restore original page access.\n");
            return false;
        }
        Word pos = 0;
        for (const auto &edit : profile::edits) {
            for (Word i = 0; i < edit.length; ++i) {
                original[pos++] = at(edit.address)[i];
                at(edit.address)[i] = edit.code[i];
            }
        }
        if (hasCorrections() && crc32(at(textVA), textSize) == profile::correctedTextCrc &&
            flush() && restoreAccess())
            return true;
        if (!rollback())
            OutputDebugStringA("PharaohMod: rollback incomplete. Restart the game.\n");
        return false;
    }
};

bool attach() {
    if (!isPharaoh())
        return false;
    const Word current = crc32(at(textVA), textSize);
    if (current == profile::correctedTextCrc)
        return hasCorrections();
    if (current != stockTextCrc)
        return false;
    // The game selects city 1 on entering a map. Edits are startup-only.
    if (readWord(0xeaac28) != 0) {
        OutputDebugStringA("PharaohMod: load at startup before opening a city.\n");
        return false;
    }
    for (const auto &edit : profile::edits)
        if (crc32(at(edit.address), edit.length) != edit.originalCrc)
            return false;
    CityCode city;
    return city.apply();
}
} // namespace
} // namespace pharaoh

extern "C" BOOL WINAPI DllMain(HMODULE, DWORD reason, void *) {
    if (reason != DLL_PROCESS_ATTACH)
        return 1;
    const bool ready = pharaoh::attach();
    OutputDebugStringA(ready ? pharaoh::profile::active
                             : "PharaohMod: initialization refused or failed.\n");
    return ready;
}
