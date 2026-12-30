#include "print.h"
#include "drawing.h"

#define CALL(a) ((void (*)(void))(a))()
#define CITY(a) INT((a) + 0x49d8)
#define ROW INT(0xd3b198)

// Capture the actual group 61 entries sent to the text renderer. An absent
// detail is different from a row that intentionally ignores the click.
static int summary(u32 address) {
    calls = 0;
    CALL(address);
    int last = calls - 1;
    return last >= 0 && groups[last] == 61 ? entries[last] : -1;
}

static int detail(int row) {
    ROW = row;
    CITY(0xea5fd8) = 0;
    BYTE(0xe38dda) = 0;
    BYTE(0xe38dca) = 0;
    CALL(0x40d130);
    if (BYTE(0xe38dda) != 0x4f || !BYTE(0xe38dca))
        return -2;
    return summary(0x538050);
}

static int migration_row(int direction, int cause, int vacant, int arrivals, int rate, int enemies) {
    CITY(0xea3fb0) = direction;
    CITY(0xea5db0) = cause;
    CITY(0xea18a8) = vacant;
    CITY(0xea3fac) = arrivals;
    CITY(0xea3f9c) = rate;
    CITY(0xea5ea4) = enemies;
    CALL(0x4e9500);
    return summary(0x52c874);
}

static void migration(int direction, int cause, int vacant, int arrivals, int rate, int enemies) {
    value("  row=", migration_row(direction, cause, vacant, arrivals, rate, enemies));
    value(" detail=", detail(1));
    value(" shortcut=", CITY(0xea5fd8));
    line();
}

static void migration_boundaries(void) {
    // Match each summary (43..59) to the English detail for that topic.
    // War blocks the arrival click. Housing and the six sentiment causes
    // have the same report links for either direction.
    const int details[] = {-2, 66, 60, 61, 62, 63, 64, 67, 68, 69, 70, 71, 72, 73, 74, 75, 65};
    CITY(0xea1880) = 10;
    CITY(0xea5db0) = 3;
    detail(0);
    int tax = CITY(0xea5fd8);
    const int report[] = {7, 1, 1, 7, tax, 0, 0};
    int cases = 0, mismatches = 0, links = 0;
    for (int direction = 0; direction < 3; ++direction)
        for (int cause = 0; cause <= 5; ++cause)
            for (int mask = 0; mask < 32; ++mask) {
                CITY(0xea3f98) = mask & 1;
                int row = migration_row(direction, cause, !!(mask & 2), 4 + !!(mask & 4),
                                        79 + !!(mask & 8), 3 + !!(mask & 16));
                int info = detail(1);
                ++cases;
                if (row < 43 || row > 59 || info != details[row - 43])
                    ++mismatches;
                int target = row >= 45 && row <= 58 ? report[(row - 45) % 7] : 0;
                if (CITY(0xea5fd8) != target)
                    ++links;
            }
    value("Migration cases=", cases);
    value(" incorrect details=", mismatches);
    value(" incorrect shortcuts=", links);
    value(" tax report=", tax);
    line();
}

static int missing, wrong, checked;
static void religion(int count, int mood, int last) {
    for (int i = 0; i < 5; ++i)
        BYTE(0xea5c00 + 0x49d8 + i) = i < count ? mood : 50;
    BYTE(0xea5c00 + 0x49d8 + 4) = last;
    int row = summary(0x52ce65), info = detail(6);
    // Each of the 13 summary entries (125-137) has a corresponding
    // detail in the same order (138-150). All link to the religion panel.
    ++checked;
    if (info == -1)
        ++missing;
    else if (row < 125 || row > 137 || info != row + 13 || CITY(0xea5fd8) != 11)
        ++wrong;
}

void test_cases(void) {
    INT(0xeaac28) = 1;
    say("Migration, group 61. Each direction covers no cause, food, jobs, taxes, wages and slums.\n");
    for (int direction = 0; direction < 2; ++direction) {
        say(direction ? "Departures\n" : "Arrivals\n");
        for (int cause = 0; cause <= 5; ++cause)
            migration(direction, cause, 8, 0, 0, 0);
        migration(direction, 0, 0, 0, 0, 0);
    }
    say("Five arrivals, high rate, no change, war blocking arrivals and wartime departures\n");
    migration(0, 0, 8, 5, 0, 0);
    migration(0, 0, 8, 0, 80, 0);
    migration(2, 0, 8, 0, 0, 0);
    migration(0, 4, 8, 0, 0, 4);
    migration(1, 4, 8, 0, 0, 4);
    migration_boundaries();
    // Vary the fifth god through all favor levels against four peers.
    // Include mixed angry and happy groups and both severity boundaries.
    const int moods[] = {19, 20, 29, 30, 39, 40, 50, 60, 61, 70, 71, 100};
    for (unsigned i = 0; i < sizeof(moods) / sizeof(*moods); ++i)
        for (int n = 0; n <= 4; ++n)
            for (int last = 0; last <= 100; ++last)
                religion(n, moods[i], last);
    value("Religion cases=", checked);
    value(" missing detail=", missing);
    value(" inconsistent detail=", wrong);
    line();
}
