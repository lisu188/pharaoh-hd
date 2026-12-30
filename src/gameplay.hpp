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
constexpr Word correctedTextCrc = 0x61ffb78b;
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

// The preview must still mark the footprint, but it cannot release
// orders, shipwrights or ferries, or reset the number of gatherers away
// from home. Actual demolition follows the original release paths.
constexpr Byte previewBuilding[] = {
    0x85, 0xdb,                               // test ebx,ebx (preview)
    0x0f, 0x85, 0xb3, 0x00, 0x00, 0x00,       // jnz 474c29 (mark only)
    0x0f, 0xb6, 0x86, 0x99, 0x9a, 0x79, 0x00, // movzx eax,byte ptr [esi+799a99]
    0x85, 0xc0,                               // test eax,eax (order slot)
    0x74, 0x0c,                               // jz 474b8d
    0x6b, 0xc8, 0x31,                         // imul ecx,eax,49
    0x90,
};

// Shipwright allocation returns 1..10. Allow departure from the last
// queue as well as entry. The existing zero check stays in place.
constexpr Byte lastShipwright[] = {0x77}; // jae -> ja after cmp al,10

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

// Match the Chief Overseer's immigration and departure summaries. ESI is
// the game's migration cause. Values 0..3 have shortcuts, higher values
// already skip this table. Taxes should open the same report as tax advice.
constexpr Byte migrationShortcut[] = {
    0x0f, 0xb6, 0xbe, 0xf3, 0x80, 0x53, 0x00, // movzx edi,byte ptr [esi+5380f3]
    0xeb, 0x0a,                               // jmp 5380fd
    1, 1, 7, 12,                              // wages, jobs, food, taxes
    0x90,
};

constexpr Byte incoming[] = {0}; // cmp ecx,0 selects arrivals, including the war check
constexpr Byte arriving[] = {66}; // settlers arriving, group 61
constexpr Byte reasonForArrivals[] = {
    0x7d, 0xd7,       // jge 53812c (reuse the successful arrivals message)
    0x83, 0xfe, 0x04, // cmp esi,4
    0x7c, 0x07,       // jl 538161 (wages, jobs, food and taxes use entries 61..64)
    0x83, 0xc6, 0x02, // add esi,2 (skip 65 and 66 to reach slums or sentiment)
    0x90, 0x90, 0x90, 0x90,
};
constexpr Byte outgoing[] = {0x49, 0x90}; // dec ecx, ZF now means direction 1
constexpr Byte steady[] = {65};          // general advice for little change

// The summary counts favor < 30 and > 70. Its last two positive entries
// cover three gods and four or more gods. The detail uses the same buckets.
constexpr Byte unhappy[] = {30};
constexpr Byte happy[] = {70};
constexpr Byte happyGods[] = {
    0x6a, 0x04, 0x5e,                   // push 4, pop esi
    0x39, 0xce,                         // cmp esi,ecx
    0x0f, 0x4f, 0xf1,                   // cmovg esi,ecx
    0x81, 0xc6, 0x92, 0x00, 0x00, 0x00, // add esi,146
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
    {0x474b6e, 0x5e42da03, previewBuilding, sizeof(previewBuilding)},
    {0x4a43c8, 0x1b0ecf0b, lastShipwright, sizeof(lastShipwright)},
    {0x4e86e1, 0xadeebd7e, ageDeaths, sizeof(ageDeaths)},
    {0x4e8c42, 0x67aa5695, freshReason, sizeof(freshReason)},
    {0x4e92fd, 0x856a5aa8, noMoreDeaths, sizeof(noMoreDeaths)},
    {0x4ea454, 0x767e115c, survival, sizeof(survival)},
    {0x52c7a2, 0xe96ccf45, zeroSummary, sizeof(zeroSummary)},
    {0x5380b2, 0xfd174244, detail, sizeof(detail)},
    {0x5380ea, 0xc97d81ec, migrationShortcut, sizeof(migrationShortcut)},
    {0x538105, 0xa505df1b, incoming, sizeof(incoming)},
    {0x53812d, 0xa3b36a04, arriving, sizeof(arriving)},
    {0x538153, 0xac7127da, reasonForArrivals, sizeof(reasonForArrivals)},
    {0x538178, 0xe59504e5, outgoing, sizeof(outgoing)},
    {0x5381a8, 0x3dd7ffa7, steady, sizeof(steady)},
    {0x5383a5, 0xe7b74777, unhappy, sizeof(unhappy)},
    {0x5383bf, 0xfd6d930a, happy, sizeof(happy)},
    {0x538451, 0xce53d91f, happyGods, sizeof(happyGods)},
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
static_assert(editCount == 19 && editBytes == 223);
} // namespace pharaoh
