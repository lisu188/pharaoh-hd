// An isolated 32-bit test VM. The five function addresses in start.s stand
// in for the OS. No game or DLL runs as a process on the host.
#include "print.h"

#define STDCALL __attribute__((stdcall))
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define HOST 0x400000u
#define STOCK 0x1c00000u
#define SAVED 0x1e00000u
#define SIZE 0x16f000u

static const u32 pages[] = {
    0x45a000, 0x46e000, 0x474000, 0x4a4000, 0x4e8000, 0x4e9000, 0x4ea000, 0x52c000, 0x538000,
#ifdef PHARAOH_HD
    0x407000, 0x40c000, 0x4cf000, 0x4d8000, 0x4d9000, 0x4da000, 0x4db000, 0x4dd000,
    0x51e000, 0x51f000, 0x520000, 0x52f000, 0x536000, 0x537000, 0x53e000,
#ifdef PHARAOH_4K
    0x43e000,
#endif
#endif
};
// Independent list of permitted byte ranges, including the display changes.
static const struct {
    u32 va, size;
} edits[] = {
#ifdef PHARAOH_HD
    {0x40765e, 2},  {0x40768b, 2},   {0x4078a7, 3},   {0x4078df, 2},
    {0x40cad2, 2},  {0x40cad7, 2},   {0x40cbec, 2},   {0x40cbf1, 2},
#endif
#ifdef PHARAOH_4K
    {0x43ed79, 132},
#endif
    {0x45a60a, 68}, {0x46e47e, 1},   {0x474b6e, 23},  {0x4a43c8, 1},
#ifdef PHARAOH_HD
    {0x4cfa0a, 2},  {0x4cfa0f, 2},   {0x4cfda3, 2},   {0x4cfdad, 2},
    {0x4d81af, 2},  {0x4d81b4, 2},   {0x4d9b35, 2},
    {0x4d9b5a, 2},  {0x4da35a, 2},   {0x4da386, 2},   {0x4da809, 2},  {0x4da835, 2},
    {0x4dabee, 2},  {0x4dac1a, 2},   {0x4db0bf, 2},   {0x4db0ed, 2},  {0x4db610, 2},
    {0x4db63d, 2},  {0x4dbb8a, 2},   {0x4dbbb6, 2},
#ifdef PHARAOH_4K
    {0x4ddee7, 17}, {0x4ddf3d, 17},
#else
    {0x4ddee8, 2},  {0x4ddef3, 3},
    {0x4ddf3e, 2},  {0x4ddf49, 3},
#endif
#endif
    {0x4e86e1, 9},  {0x4e8c42, 26},  {0x4e92fd, 1},   {0x4ea454, 15},
#ifdef PHARAOH_HD
    {0x51e930, 89}, {0x51e995, 85},
#ifdef PHARAOH_4K
    {0x51ea62, 247},
#else
    {0x51ea62, 248},
#endif
    {0x51ebab, 54}, {0x51f4a8, 2},
    {0x51f4c5, 2},  {0x51f4d2, 2},   {0x51f4dc, 2},   {0x51f4e6, 2},  {0x51f517, 2},
    {0x51f54a, 2},  {0x51f583, 2},   {0x51f5b8, 2},   {0x51f5cc, 2},  {0x51fe11, 2},
    {0x51fe1d, 2},  {0x51ff39, 55},  {0x520d0c, 2},   {0x520d11, 2},
#endif
    {0x52c7a2, 1},
#ifdef PHARAOH_HD
    {0x52f8d1, 5},
#ifdef PHARAOH_4K
    {0x536670, 158}, {0x537100, 58},
#else
    {0x536670, 157}, {0x537120, 26},
#endif
#endif
    {0x5380b2, 29}, {0x5380ea, 14}, {0x538105, 1}, {0x53812d, 1}, {0x538153, 14},
    {0x538178, 2},  {0x5381a8, 1},  {0x5383a5, 1}, {0x5383bf, 1}, {0x538451, 14},
#ifdef PHARAOH_HD
    {0x53e6a4, 6},
#endif
};
static u32 access[COUNT(pages)], module, protection_calls, flushes, logs;
static u32 fail_protect, fail_flush;
extern void test_cases(void);

static void require_at(int condition, int source_line) {
    if (!condition) {
        value("FAIL in driver.c at line ", source_line);
        line();
        asm volatile("outl %0,$0xf4" ::"a"(1));
        for (;;)
            asm volatile("hlt");
    }
}
#define REQUIRE(expr) require_at(!!(expr), __LINE__)

static int dll(u32 reason) {
    return ((int(STDCALL *)(u32, u32, u32))0x10001000)(0x10000000, reason, 0);
}

u32 STDCALL game_module(u32 name) {
    REQUIRE(name == 0);
    return module;
}
u32 STDCALL this_process(void) { return ~0u; }
void STDCALL record_log(const char *msg) {
    REQUIRE(msg[0] == 'P' && msg[1] == 'h');
    ++logs;
}
int STDCALL protect_page(u32 start, u32 length, u32 mode, u32 *old) {
    REQUIRE(length == 4096);
    for (u32 i = 0; i < COUNT(pages); ++i) {
        if (start != pages[i])
            continue;
        // Alternate simulated RX protections so a shared "old mode" would fail.
        REQUIRE(mode == (access[i] == 4 ? (i % 2 ? 0x80 : 0x20) : 4));
        if (++protection_calls == fail_protect)
            return 0;
        *old = access[i];
        access[i] = mode;
        return 1;
    }
    REQUIRE(0);
    return 0;
}
int STDCALL flush_code(u32 process, u32 base, u32 length) {
    REQUIRE(process == ~0u && base == 0x401000 && length == 0x16d24d);
    for (u32 i = 0; i < COUNT(pages); ++i)
        REQUIRE(access[i] == 4);
    return ++flushes != fail_flush;
}

static void reset(void) {
    module = HOST;
    fail_protect = fail_flush = protection_calls = flushes = logs = 0;
    for (u32 i = 0; i < COUNT(pages); ++i)
        access[i] = i % 2 ? 0x80 : 0x20;
}
static void restored(void) {
    for (u32 i = 0; i < COUNT(pages); ++i)
        REQUIRE(access[i] == (i % 2 ? 0x80u : 0x20u));
}
static void unchanged(void) {
    restored();
    for (u32 i = 0; i < SIZE; ++i)
        REQUIRE(BYTE(HOST + i) == BYTE(STOCK + i));
}
static void guard_cases(void) {
    REQUIRE(dll(0) && dll(2) && dll(3));
    REQUIRE(!logs && !protection_calls && !flushes);
    module = 0;
    REQUIRE(!dll(1));
    module = HOST;
    BYTE(HOST + 0x100) ^= 1; // time stamp
    REQUIRE(!dll(1));
    BYTE(HOST + 0x100) ^= 1;
    BYTE(0x410000) ^= 1; // unrecognized code away from any edit
    REQUIRE(!dll(1));
    BYTE(0x410000) ^= 1;
    BYTE(0x52c7a2) = 31; // partially modified executable
    REQUIRE(!dll(1));
    BYTE(0x52c7a2) = BYTE(STOCK + 0x12c7a2);
    INT(0xeaac28) = 1;
    REQUIRE(!dll(1));
    INT(0xeaac28) = 0;
    REQUIRE(!protection_calls && !flushes);
    unchanged();
    say("Unrelated hosts, changed code, late loading and non-attach events passed.\n");
    for (u32 i = 1; i <= 2 * COUNT(pages); ++i) {
        reset();
        fail_protect = i;
        REQUIRE(!dll(1));
        REQUIRE(i > COUNT(pages) ? flushes == 2 : flushes == 0);
        REQUIRE(protection_calls == (i <= COUNT(pages) ? 2 * i - 1 : 4 * COUNT(pages) - 1));
        unchanged();
    }
    reset();
    fail_flush = 1;
    // A failed flush leaves the pages writable for immediate rollback.
    REQUIRE(!dll(1) && flushes == 2 && protection_calls == 2 * COUNT(pages));
    unchanged();
    value("All ", 2 * COUNT(pages));
    say(" simulated page failures and one failed cache flush passed.\n");
}

void run_tests(void) {
    u32 mode;
    asm volatile("mov $fixed_mode,%0" : "=r"(mode));
    if (mode == 0) {
        test_cases();
        return;
    }
    // Preserve the suite's sparse entry, return and presentation stubs while
    // the DLL inspects an unmodified PE header and complete executable section.
    for (u32 i = 0; i < SIZE; ++i) {
        BYTE(SAVED + i) = BYTE(HOST + i);
        BYTE(HOST + i) = BYTE(STOCK + i);
    }
    reset();
    if (mode == 2)
        guard_cases();
    reset();
    REQUIRE(dll(1) && protection_calls == 2 * COUNT(pages) && flushes == 1);
    restored();
    INT(0xeaac28) = 1;
    REQUIRE(dll(0) && dll(1) && protection_calls == 2 * COUNT(pages) && flushes == 1);
    INT(0xeaac28) = 0;
    restored();
#ifdef PHARAOH_COMPARE_COPY
    if (mode == 2) {
        for (u32 i = 0; i < SIZE; ++i)
            REQUIRE(BYTE(HOST + i) == BYTE(0x2000000 + i));
    }
#endif
    u32 edit = 0, changed = 0;
    u8 touched[COUNT(edits)] = {0};
    for (u32 i = 0; i < SIZE; ++i) {
        if (BYTE(HOST + i) == BYTE(STOCK + i)) {
            BYTE(HOST + i) = BYTE(SAVED + i);
            continue;
        }
        while (edit < COUNT(edits) && HOST + i >= edits[edit].va + edits[edit].size)
            ++edit;
        REQUIRE(edit < COUNT(edits) && HOST + i >= edits[edit].va);
        touched[edit] = 1;
        ++changed;
    }
    for (u32 j = 0; j < COUNT(edits); ++j)
        REQUIRE(touched[j]);
#ifdef PHARAOH_4K
    REQUIRE(changed == 1091);
#elif defined(PHARAOH_HD)
    REQUIRE(changed == 936);
#else
    REQUIRE(changed == 190);
#endif
    if (mode == 2) {
        value("Reattach passed. Changed bytes in the ", COUNT(edits));
        value(" allowed ranges = ", changed);
        line();
        return;
    }
    test_cases();
}
