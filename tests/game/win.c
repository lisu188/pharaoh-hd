#include "population.h"
static int called;
void event(int code) { called = code; }
static void test(int duration, int ahead, int goal, int culture) {
    BYTE(0xe38dda) = 0;
    BYTE(0xe38dd9) = 0;
    BYTE(0xe38dd8) = 0;
    INT(0xe38ebc) = 1;
    SHORT(0x784b60) = 0;
    SHORT(0x7848d8) = -2400;
    INT(0x784c50) = INT(0x784c48) = INT(0x784c58) = 0;
    INT(C(0xea5f84)) = INT(C(0xea5f88)) = 0;
    INT(C(0xea6018)) = 2;
    BYTE(0x784c3c) = !!culture;
    INT(0x784c24) = culture;
    INT(C(0xea5b3c)) = 40;
    if (duration > 0) {
        CALL(0x409080);
        INT(0x784c54) = duration;
    }
    if (duration < 0) {
        CALL(0x409020);
        INT(0x784c4c) = -duration;
    }
    if (goal > 0) {
        CALL(0x4090e0);
        INT(0x784c5c) = goal;
    }
    CALL(0x4de9c8);
    INT(0x78d7bc) += ahead;
    called = 0;
    CALL(0x4ea2c0);
    value("  survive=", duration);
    value(" elapsed=", ahead);
    value(" population target=", goal);
    value(" culture target=", culture);
    value(" -> flag=", (i8)BYTE(0xe38dd9));
    value(" win=", INT(C(0xea5f88)));
    value(" loss=", INT(C(0xea5f84)));
    value(" msg=", called);
    line();
}
void test_cases(void) {
    for (u32 i = 0; i < sizeof(house) / 4; i++)
        INT(0x70cdcc + 4 * i) = house[i];
    setup(10, 10, 100);
    say("Normal custom scenario, 100 residents, culture 40, no enemies. Negative duration "
        "denotes time limit.\n");
    test(0, 5, 0, 0);
    test(5, 4, 0, 0);
    test(5, 5, 0, 0);
    test(5, 6, 0, 0);
    test(1, 1, 0, 0);
    test(10, 10, 0, 0);
    test(5, 5, 1, 0);
    test(5, 4, 100, 0);
    test(5, 5, 100, 0);
    test(5, 5, 101, 0);
    test(5, 5, 0, 40);
    test(5, 5, 0, 41);
    test(-5, 5, 100, 0);
    test(0, 5, 100, 0);
    say("Control, one resident at age 98 instead of 99.\n");
    setup(10, 10, 100);
    for (int i = 0; i < 99; i++)
        AGE(i) = 1;
    AGE(98)++;
    annual(1, 1);
    test(0, 1, 99, 0);
    test(5, 5, 99, 0);
    setup(10, 10, 100);
    say("Age step, 100 starting residents, one of each age, 99 still in homes.\n");
    for (int i = 0; i < 100; i++)
        AGE(i) = 1;
    annual(1, 1);
    test(0, 1, 99, 0);
    test(0, 1, 98, 0);
    test(5, 5, 99, 0);
    say("Control, time limit without another objective.\n");
    setup(10, 10, 100);
    test(-5, 4, 0, 0);
    test(-5, 5, 0, 0);
    say("Control, 6 enemies and 100 of 1000 peak residents remain.\n");
    INT(C(0xea5ea4)) = 6;
    INT(C(0xea5f0c)) = 1000;
    test(5, 5, 0, 0);
}
