#include "print.h"
#include "models.h"
#define CITY 1
#define C(a) ((a) + 0x49d8 * CITY)
#define AGE(i) SHORT(C(0xea3e34) + 2 * (i))
#define N INT(C(0xea1894))
#define DEATHS INT(C(0xea3f50))
#define BIRTHS INT(C(0xea3f4c))
#define OCC(i) SHORT(0x799afc + 0x108 * (i))
#define CALL(a) ((void (*)(void))(a))()
#define CNT ((int (*)(int))0x458f80)(CITY)
static void setup(int size, int perhouse, int health) {
    for (int i = 0; i < 0x49d8; i++)
        BYTE(C(0xea1870) + i) = 0;
    for (int i = 0; i < 400; i++) {
        int h = 0x799ae0 + i * 0x108;
        BYTE(h) = i < size;
        BYTE(h + 5) = 1;
        SHORT(h + 0x12) = 8;
        OCC(i) = i < size ? perhouse : 0;
        SHORT(h + 0x20) = 1;
    }
    INT(0xeaac28) = CITY;
    INT(0xe39080) = 2;
    INT(0x78d790) = size;
    BYTE(C(0xea1872)) = 1;
    INT(C(0xea1880)) = 45; // Neutral migration band.
    INT(C(0xea5f0c)) = size * perhouse;
    INT(C(0xea1888)) = health;
    N = size * perhouse;
}
static void annual(int yr, int log) {
    int prev = N, oldest = AGE(99);
    int prior = CNT;
    CALL(0x4e8630);
    CALL(0x458440); // Refresh occupied houses from the building records.
    CALL(0x458540); // Full demographic update, including migration and working-age totals.
    int now = CNT, mismatch = prev + BIRTHS - DEATHS - N;
    if (log || (mismatch && yr <= 60)) {
        value("  year ", yr);
        value(" before=", prev);
        value(" age99=", oldest);
        value(" deaths=", DEATHS);
        value(" births=", BIRTHS);
        value(" census=", N);
        value(" residents=", now);
        value(" new gap=", mismatch);
        line();
    }
    if (now != prior - DEATHS + BIRTHS)
        say("Unexpected house change\n");
}
