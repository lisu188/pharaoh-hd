#include "population.h"
void test_cases(void) {
    for (u32 i = 0; i < sizeof(house) / 4; i++)
        INT(0x70cdcc + 4 * i) = house[i];
    say("100 residents, ages 0-98 and one extra age 98, then repeat with age 99 instead.\n");
    for (int k = 0; k < 2; k++) {
        setup(10, 10, 100);
        for (int i = 0; i < 99; i++)
            AGE(i) = 1;
        AGE(98 + k)++;
        annual(1, 1);
    }
    say("No other person is in the oldest decade after the shift.\n");
    setup(10, 10, 100);
    AGE(29) = 99;
    AGE(99) = 1;
    annual(1, 1);
    say("Second population example, 300 residents, 293 age 5-49, 6 age 90-95, one age 99.\n");
    setup(30, 10, 100);
    for (int i = 0; i < 293; i++)
        AGE(5 + i % 45)++;
    for (int i = 90; i < 96; i++)
        AGE(i) = 1;
    AGE(99) = 1;
    annual(1, 1);
    say("2000 residents 0 to 49 at year 0, repeated demographic steps, fixed health 100.\n");
    setup(200, 10, 100);
    for (int i = 0; i < 50; i++)
        AGE(i) = 40;
    for (int i = 1; i <= 80; i++)
        annual(i, i == 1 || i == 50 || i == 80);
    say("Control, a pre-existing mismatch with two aged out and one housed.\n");
    setup(1, 1, 100);
    AGE(99) = 2;
    AGE(98) = 1;
    N = 3;
    annual(1, 1);
    value("  remaining age-99 count=", AGE(99));
    line();
    say("Ages 0 to 99, 10 people each, health 10 through 100.\n");
    for (int health = 10; health <= 100; health += 10) {
        setup(100, 10, health);
        for (int age = 0; age < 100; ++age)
            AGE(age) = 10;
        value("  health=", health);
        annual(1, 1);
    }
}
