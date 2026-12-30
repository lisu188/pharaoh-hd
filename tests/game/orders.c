#include "print.h"
#define CALL(a) ((void (*)(void))(a))()
#define H(i) (0x7999d8 + 0x108 * (i))
#define ORDER(i) BYTE(H(i) + 0xc1)
#define USED(id) BYTE(0x7900c0 + 0xc4 * (id))
#define OWNER(id) SHORT(0x7900bc + 0xc4 * (id))
#define FOOD(i) BYTE(0x7900c2 + 0xc4 * ORDER(i) + 1)
#define TILE(x, y) (228 * (y) + (x))
static void clear(int a, int b) { ((void (*)(int, int, int))0x40f8f0)(a, b, 0); }
static void add(int i) {
    BYTE(H(i)) = 1;
    SHORT(H(i) + 0x10) = 71;
    SHORT(H(i) + 6) = 19 + i * 4;
    SHORT(H(i) + 8) = 20;
    BYTE(H(i) + 3) = 4;
    INT(0x78d790) = i;
    // Normal placement dispatcher calls the allocator, sets the slot and writes the
    // footprint.
    ((void (*)(int, int, int, int, int, int, int))0x470990)(1, 71, i, 19 + i * 4, 20, 4, 1);
    int covered = 0;
    for (int y = 20; y < 24; ++y)
        for (int x = 19 + i * 4; x < 23 + i * 4; ++x) {
            int tile = TILE(x, y);
            if (SHORT(0xb4e6fc + 2 * tile) == i && (INT(0xaf598c + 4 * tile) & 8))
                ++covered;
        }
    value("placed granary ", i);
    value(", footprint tiles=", covered);
    line();
}
static void status(const char *desc) {
    say(desc);
    value("  A=", BYTE(H(1)));
    value(" B=", BYTE(H(2)));
    value(" slots=", ORDER(1));
    value(",", ORDER(2));
    value("  slot1 live=", USED(1));
    value(" owner=", OWNER(1));
    value("  grain settings=", FOOD(1));
    value(",", FOOD(2));
    line();
}
static void preview(int xmax) {
    ((void (*)(int, int, int, int, int))0x46fef0)(20, 21, xmax, 21, 9);
}
static void cycle(int i) {
    INT(0xeadd6c) = i;
    INT(0xd3b198) = 1;
    CALL(0x406300);
}
static void run(int include, int repair) {
    clear(0x7900b8, 0x9920 + 0x108 * 5);
    clear(0xba746c, 0x41a);
    clear(0xaf598c, 0x32c40);
    clear(0xb4e6fc, 0x19620);
    clear(0xb285cc, 0xcb10);
    clear(0xb67d1c, 0xcb10);
    INT(0xbc95f0) = INT(0x78d788) = 0;
    INT(0xbca2d0) = INT(0xbca2d4) = 100;
    // Three road tiles ending at the west side of a 4 by 4 granary.
    for (int x = 20; x < 23; ++x)
        INT(0xaf598c + 4 * TILE(x, 21)) = 0x40;
    INT(0x705ea4 + 9 * 40) = 2; // Normal Dig cost
    INT(0xea6254) = 5000;
    add(1);
    // Take the terrain snapshot used by the drag previews.
    ((void (*)(int, int, int))0x40f860)(0xaf598c, 0x9de62c, 0x32c40);
    cycle(1);
    status("initial ");
    preview(include ? 24 : 21);
    status("preview ");
    if (include == 2) {
        ((void (*)(int, int, int, int, int))0x4743f0)(0, 20, 21, 24, 21);
        status("demolish");
        add(2);
        status("reuse   ");
        return;
    }
    preview(20);
    status("shrink  ");
    ((void (*)(int, int, int, int, int))0x4743f0)(0, 20, 21, 20, 21);
    CALL(0x4525f0);
    value("tiles cleared=", INT(0xbc971c));
    value(" start road remains=", !!(INT(0xaf598c + 4 * TILE(20, 21)) & 0x40));
    line();
    status("commit  ");
    if (repair) {
        CALL(0x46b320);
        status("rebuild ");
    }
    add(2);
    status("build B ");
    cycle(2);
    status("cycle B ");
    cycle(1);
    status("cycle A ");
    CALL(0x46b320);
    status("rebuild ");
    cycle(2);
    status("cycle B ");
}
void test_cases(void) {
    INT(0xeaac28) = 1;
    BYTE(0xea41fc + 0x49d8 + 1) = 1;
    BYTE(0xea4205 + 0x49d8 + 1) = 1;
    say("Control, drag short of A, shrink, release.\n");
    run(0, 0);
    say("Drag across A, shrink, release.\n");
    run(1, 0);
    say("Drag across A, shrink, release, rebuild before B.\n");
    run(1, 1);
    say("Control, actually demolish A before building B.\n");
    run(2, 0);
}
