// Report display geometry in a private Windows x86 test VM.
// Write HDTEST.LOG next to the executable. Never overwrite an earlier run.
// Only numeric display geometry, version and timing are collected.
#include "modes.hpp"

using DWORD = unsigned long;
using WORD = unsigned short;
using HANDLE = void *;
struct Rect { long left, top, right, bottom; };
struct Version {
    DWORD size, major, minor, build, platform;
    char servicePack[128];
};
static_assert(sizeof(Version) == 148);
struct Mode {
    char device[32];
    WORD spec, version, size, extra;
    DWORD fields;
    char printerFields[60];  // Unused fields before dmBitsPerPel in DEVMODEA.
    DWORD bits, width, height, flags, frequency;
    DWORD tail[8];
};
static_assert(sizeof(DWORD) == 4 && sizeof(HANDLE) == 4 && sizeof(Mode) == 156);
static_assert(__builtin_offsetof(Mode, bits) == 104 && __builtin_offsetof(Mode, width) == 108);

#define API __declspec(dllimport) __stdcall
extern "C" {
API HANDLE CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
API DWORD GetModuleFileNameA(HANDLE, char *, DWORD);
API int WriteFile(HANDLE, const char *, DWORD, DWORD *, void *);
API int FlushFileBuffers(HANDLE);
API int CloseHandle(HANDLE);
API int GetVersionExA(Version *);
API DWORD GetTickCount();
API void Sleep(DWORD);
__declspec(dllimport) __declspec(noreturn) void __stdcall ExitProcess(DWORD);
API int GetSystemMetrics(int);
API HANDLE GetForegroundWindow();
API int GetClientRect(HANDLE, Rect *);
API HANDLE GetDC(HANDLE);
API int ReleaseDC(HANDLE, HANDLE);
API int GetDeviceCaps(HANDLE, int);
API int EnumDisplaySettingsA(const char *, DWORD, Mode *);
__declspec(dllimport) int __cdecl wsprintfA(char *, const char *, ...);
}

namespace {
// All format strings are fixed literals with at most six 32-bit numbers.
char line[256];
HANDLE logFile;

void openReport() {
    char path[260];
    DWORD n = GetModuleFileNameA(nullptr, path, sizeof(path));
    if (!n || n >= sizeof(path)) ExitProcess(1);
    while (n && path[n - 1] != '\\') --n;
    constexpr char report[] = "HDTEST.LOG";
    if (!n || n + sizeof(report) > sizeof(path)) ExitProcess(1);
    for (char ch : report) path[n++] = ch;
    // GENERIC_WRITE, FILE_SHARE_READ, CREATE_NEW, FILE_ATTRIBUTE_NORMAL.
    logFile = CreateFileA(path, 0x40000000, 1, nullptr, 1, 128, nullptr);
    if (logFile == reinterpret_cast<HANDLE>(-1)) ExitProcess(2);
}

void record(int size) {
    DWORD written = 0;
    if (size <= 0 || static_cast<unsigned>(size) >= sizeof(line) ||
        !WriteFile(logFile, line, size, &written, nullptr) ||
        written != static_cast<DWORD>(size) || !FlushFileBuffers(logFile)) ExitProcess(3);
}

bool modes(WORD bytes) {
    static Mode mode;
    static display_test::Modes counts;
    unsigned count = 0;
    for (; count <= display_test::Modes::limit; ++count) {
        mode.size = bytes;
        mode.extra = 0;
        if (!EnumDisplaySettingsA(nullptr, count, &mode))
            break;
        if (count == display_test::Modes::limit) {
            record(wsprintfA(line, "Enumeration capped, partial counts only\r\n"));
            break;
        }
        counts.add({int(mode.width), int(mode.height)}, mode.bits);
    }
    if (!count)
        return false;
    record(wsprintfA(line, "Enumerated %u modes\r\n", count));
    for (const auto &entry : counts.entries)
        record(wsprintfA(line, "%dx%d modes at 8bpp %u, 16bpp %u\r\n",
                         entry.size.width, entry.size.height, entry.indexed, entry.highColor));
    return true;
}

struct Observation {
    int width, height, bits, clientWidth, clientHeight;
    bool same(const Observation &s) const {
        return width == s.width && height == s.height && bits == s.bits &&
               clientWidth == s.clientWidth && clientHeight == s.clientHeight;
    }
};
} // namespace

extern "C" void __stdcall Start() {
    openReport();
    const DWORD start = GetTickCount();
    static Version version{};
    version.size = sizeof(version);
    if (GetVersionExA(&version))
        record(wsprintfA(line, "Windows %lu.%lu build %lu\r\n", version.major,
                         version.minor, display_test::buildNumber(version.platform, version.build)));
    else
        record(wsprintfA(line, "Windows version unavailable\r\n"));
    // Retry with the shorter legacy DEVMODEA only if the first call failed.
    if (!modes(sizeof(Mode)) && !modes(124))
        record(wsprintfA(line, "No modes enumerated\r\n"));
    Observation last{};
    unsigned rows = 0;
    // End on guest shutdown, after one hour, or after 160 geometry changes.
    for (unsigned sample = 0; sample < 7200 && rows < 160; ++sample) {
        Rect rect;
        if (GetClientRect(GetForegroundWindow(), &rect)) {
            HANDLE dc = GetDC(nullptr);
            // BITSPIXEL and PLANES. A zero value means no device context.
            const int bits = dc ? GetDeviceCaps(dc, 12) * GetDeviceCaps(dc, 14) : 0;
            if (dc) ReleaseDC(nullptr, dc);
            Observation now{GetSystemMetrics(0), GetSystemMetrics(1), bits,
                            int(rect.right - rect.left), int(rect.bottom - rect.top)};
            if (!now.same(last)) {
                last = now;
                ++rows;
                record(wsprintfA(line, "%lu ms Screen %dx%dx%d client %dx%d\r\n",
                                 GetTickCount() - start, now.width, now.height,
                                 now.bits, now.clientWidth, now.clientHeight));
            }
        }
        Sleep(500);
    }
    CloseHandle(logFile);
    ExitProcess(0);
}
