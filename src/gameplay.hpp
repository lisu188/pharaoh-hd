#pragma once

// English GOG Pharaoh Gold 2.1.0.0, x86. Each edit stays inside the original
// routine. No pointers to this DLL are left in the game.
namespace pharaoh {
using Byte = unsigned char;
using Word = unsigned int;
static_assert(sizeof(Word) == 4);

constexpr Word imageBase = 0x00400000;
constexpr Word textVA = 0x00401000;
constexpr Word textSize = 0x0016d24d;
constexpr Word stockTextCrc = 0x3446c8af;
constexpr Word correctedTextCrc = 0x643aafaf;
constexpr Word pageSize = 4096;

// The year-end code consumes EDI (income), ESI (expenses) and EAX (zero).
// Adding rows directly from the city record frees room for the two missing
// expense categories. The game adds the assessed tribute afterwards.
constexpr Byte ledger[] = {
    0x8b, 0xb9, 0xc0, 0x44, 0xea, 0x00, // mov edi,[ecx+ea44c0]  tax
    0x03, 0xb9, 0xd8, 0x44, 0xea, 0x00, // add edi,[ecx+ea44d8]  exports
    0x03, 0xb9, 0x1c, 0x60, 0xea, 0x00, // add edi,[ecx+ea601c]  mined gold
    0x03, 0xb9, 0xc4, 0x5c, 0xea, 0x00, // add edi,[ecx+ea5cc4]  gifts
    0x8b, 0xb1, 0x00, 0x45, 0xea, 0x00, // mov esi,[ecx+ea4500]  salary
    0x03, 0xb1, 0xe8, 0x44, 0xea, 0x00, // add esi,[ecx+ea44e8]  interest
    0x03, 0xb1, 0xf8, 0x44, 0xea, 0x00, // add esi,[ecx+ea44f8]  construction
    0x03, 0xb1, 0x8c, 0x44, 0xea, 0x00, // add esi,[ecx+ea448c]  wages
    0x03, 0xb1, 0xe0, 0x44, 0xea, 0x00, // add esi,[ecx+ea44e0]  imports
    0x03, 0xb1, 0xf0, 0x44, 0xea, 0x00, // add esi,[ecx+ea44f0]  theft
    0x03, 0xb1, 0xc4, 0x5f, 0xea, 0x00, // add esi,[ecx+ea5fc4]  requests and festivals
    0x90, 0x90,
};

// Low byte of the construction displacement in the advice calculation.
constexpr Byte lastConstruction[] = {0xf8}; // ea44fc -> ea44f8

constexpr Byte reserveOrders[] = {
    0x85, 0xdb,       // test ebx,ebx   (preview flag)
    0x75, 0x11,       // jnz 474b8d     (skip freeing the record)
    0x0f, 0xb6, 0xc0, // movzx eax,al   (nonzero slot)
    0x6b, 0xc8, 0x31, // imul ecx,eax,49. The following store scales by four.
    0x90, 0x90, 0x90,
};

// After removal from homes, [esp] is still the city argument, EAX is the
// actual count and EDI is the age-99 count already lost in the age shift.
// Carry all deaths in EDI while passing only ordinary deaths to the census.
constexpr Byte ageDeaths[] = {
    0x8b, 0x0c, 0x24, // mov ecx,[esp]
    0x97,             // xchg eax,edi
    0x89, 0xfa,       // mov edx,edi
    0x29, 0xc2,       // sub edx,eax
    0x52,             // push edx
};
// The sole caller is the annual age update. Handle a pre-existing mismatch
// where fewer residents could be removed from homes than aged out.
constexpr Byte noMoreDeaths[] = {0x7e}; // je -> jle after test edi,edi

// Start each sentiment calculation with no cause, or food for a negative
// food score. Later comparisons keep the game's original tie breaking.
constexpr Byte freshReason[] = {
    0x69, 0xcd, 0xd8, 0x49, 0, 0,       // imul ecx,ebp,49d8h
    0x31, 0xd2,                         // xor edx,edx
    0x31, 0xc0,                         // xor eax,eax
    0x85, 0xdb,                         // test ebx,ebx
    0x7d, 0x03,                         // jge store
    0x89, 0xd8,                         // mov eax,ebx
    0x42,                               // inc edx
    0x89, 0x91, 0xb0, 0x5d, 0xea, 0x00, // store: mov [ecx+ea5db0],edx
    0x90, 0x90, 0x90,
};

// Only reached when there are no non-time goals. Survival keeps the initial
// eligible state. The original deadline and defeat checks still run.
constexpr Byte survival[] = {
    0x85, 0xf6,                         // test esi,esi
    0x75, 0x0b,                         // jnz 4ea463 (count Survival)
    0x88, 0x1d, 0xd9, 0x8d, 0xe3, 0x00, // mov [e38dd9],bl (clear eligible)
    0x85, 0xed,                         // test ebp,ebp (Time Limit)
    0x74, 0x11,                         // je 4ea473
    0x90,
};

constexpr Byte zeroSummary[] = {31}; // group 61 entries 32..36, one-based cause

// ECX already holds cause - 1. ESI starts at -1 (no detail), and EDI is
// the relevant Overseer shortcut. Retain the game's handling of scores >=50.
constexpr Byte detail[] = {
    0x83, 0xf8, 0x64,             // cmp eax,100
    0x7d, 0x18,                   // jge 5380cf (done)
    0x83, 0xf8, 0x32,             // cmp eax,50
    0x7d, 0x0a,                   // jge general
    0x83, 0xf9, 0x04,             // cmp ecx,4
    0x77, 0x05,                   // ja general (also covers no cause)
    0x8d, 0x71, 0x25,             // lea esi,[ecx+37]
    0xeb, 0x09,                   // jmp 5380cf
    0xbe, 0x2a, 0x00, 0x00, 0x00, // general: mov esi,42
    0x31, 0xff,                   // xor edi,edi
    0x90, 0x90,
};

struct Edit {
    Word address;
    Word originalCrc;
    const Byte *code;
    Word length;
};

constexpr Edit edits[] = {
    {0x45a60a, 0xf522a315, ledger, sizeof(ledger)},
    {0x46e47e, 0x660951ba, lastConstruction, sizeof(lastConstruction)},
    {0x474b78, 0x94d769b9, reserveOrders, sizeof(reserveOrders)},
    {0x4e86e1, 0xadeebd7e, ageDeaths, sizeof(ageDeaths)},
    {0x4e8c42, 0x67aa5695, freshReason, sizeof(freshReason)},
    {0x4e92fd, 0x856a5aa8, noMoreDeaths, sizeof(noMoreDeaths)},
    {0x4ea454, 0x767e115c, survival, sizeof(survival)},
    {0x52c7a2, 0xe96ccf45, zeroSummary, sizeof(zeroSummary)},
    {0x5380b2, 0xfd174244, detail, sizeof(detail)},
};

constexpr Word editCount = sizeof(edits) / sizeof(edits[0]);
constexpr Word pageOf(Word va) { return va & ~(pageSize - 1); }

template <Word N> constexpr Word checkedLength(const Edit (&entries)[N]) {
    Word limit = textVA;
    Word total = 0;
    for (const auto &edit : entries) {
        if (edit.address < limit || edit.address + edit.length > textVA + textSize ||
            pageOf(edit.address) != pageOf(edit.address + edit.length - 1))
            return 0;
        limit = edit.address + edit.length;
        total += edit.length;
    }
    return total;
}
constexpr Word editBytes = checkedLength(edits);
static_assert(editCount == 9 && editBytes == 163);
} // namespace pharaoh
