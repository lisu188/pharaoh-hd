#pragma once

// The cross build uses only the x86 Kernel32 ABI. A native Windows build uses
// the platform declarations. Neither build needs a DLL initialization thread.
#if !defined(_WIN32) || !(defined(_M_IX86) || defined(__i386__))
#error Build this DLL for 32-bit Windows x86.
#endif
#ifdef PHARAOH_FREESTANDING
using BOOL = int;
using DWORD = unsigned long;
using HMODULE = void *;
using HANDLE = void *;
#define WINAPI __stdcall
constexpr DWORD DLL_PROCESS_ATTACH = 1;
constexpr DWORD PAGE_READWRITE = 4;
extern "C" {
__declspec(dllimport) HMODULE WINAPI GetModuleHandleA(const char *);
__declspec(dllimport) HANDLE WINAPI GetCurrentProcess();
__declspec(dllimport) BOOL WINAPI VirtualProtect(void *, unsigned, DWORD, DWORD *);
__declspec(dllimport) BOOL WINAPI FlushInstructionCache(HANDLE, const void *, unsigned);
__declspec(dllimport) void WINAPI OutputDebugStringA(const char *);
}
#else
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
static_assert(sizeof(void *) == 4 && sizeof(DWORD) == 4);
