#include "print.h"
#include "models.h"
#include "drawing.h"
#define SENT INT(0xea6258)
#define WHY INT(0xeaa788)
#define RATE INT(0xea6250)
#define WORK INT(0xea8e44)
#define WAGE INT(0xea8e50)
#define FEED(i) BYTE(0x799b5f + 0x108 * (i))
#define FEEL(i) BYTE(0x799ba2 + 0x108 * (i))
static void panel(void) {
    calls = 0;
    ((void (*)(void))0x52c70c)();
    value("tax=", RATE);
    value(" sent=", SENT);
    value(" cause=", WHY);
    for (int i = 0; i < calls; i++)
        show(i);
    // Open the accompanying detail for the first row of the Chief Overseer screen.
    INT(0xd3b198) = 0;
    calls = 0;
    ((void (*)(void))0x538050)();
    say(" | detail");
    if (calls == 1) {
        value(" [", groups[0]);
        value("/", entries[0]);
        say("]");
        // Identify the topic from words in the actual game text, independently of its index.
        const char *s = lookup(groups[0], entries[0]);
        const char *terms[] = {"food shortage is",         "lack of jobs here",
                               "high tax rate is",         "paltry wages",
                               "social inequality angers", "Low wages,"};
        const char *subjects[] = {"food", "jobs", "taxes", "wages", "slums", "general"};
        int first = -1;
        for (; *s && first < 0; ++s) {
            for (int j = 0; j < 6; ++j) {
                int k = 0;
                while (terms[j][k] && s[k] == terms[j][k])
                    ++k;
                if (!terms[j][k]) {
                    first = j;
                    break;
                }
            }
        }
        say(" ");
        say(first >= 0 ? subjects[first] : "check wording");
    } else
        value(" count=", calls);
    line();
}
static void sweep(void) {
    // All possible ordinary sentiment scores and the five specific causes.
    int short0 = 0, short1 = 0, long_bad = 0, high_bad = 0;
    for (int score = 0; score <= 100; ++score) {
        for (int cause = 1; cause <= 5; ++cause) {
            WHY = cause;
            SENT = score;
            calls = 0;
            ((void (*)(void))0x52c70c)();
            if (score < 50 && (calls != 2 || groups[1] != 61 || entries[1] != 31 + cause)) {
                if (score == 0)
                    ++short0;
                else
                    ++short1;
            }
            if (score >= 50 && calls != 1)
                ++high_bad;
            calls = 0;
            INT(0xd3b198) = 0;
            ((void (*)(void))0x538050)();
            if (score < 50 && (calls != 1 || groups[0] != 61 || entries[0] != 36 + cause))
                ++long_bad;
            if (score >= 50 && score < 100 &&
                (calls != 1 || groups[0] != 61 || entries[0] != 42))
                ++high_bad;
            if (score == 100 && calls)
                ++high_bad;
        }
    }
    say("Five named causes across sentiment 0-100\n");
    value("  wrong summary at 0=", short0);
    value("/5, wrong summary at 1-49=", short1);
    value("/245, wrong detail at 0-49=", long_bad);
    value("/250, unexpected output at 50-100=", high_bad);
    line();
}
static void tick(void) {
    ((void (*)(void))0x4e8840)();
    panel();
}
static void init(int level, int n, int mood, int food) {
    INT(0xeaac28) = 1;
    INT(0xe39080) = 2;
    INT(0xe38ebc) = 1;
    SENT = mood;
    INT(0xeaa780) = mood;
    INT(0xea626c) = n * house[level * 22 + 18];
    INT(0x78d790) = n;
    for (int i = 0; i < 80; i++) {
        int h = 0x799ae0 + i * 0x108;
        BYTE(h) = i < n;
        BYTE(h + 5) = 1;
        SHORT(h + 0x12) = level;
        SHORT(h + 0x1c) = house[level * 22 + 18];
        FEEL(i) = mood;
        FEED(i) = food;
        BYTE(h + 0xbc) = 0;
        INT(h + 0xe4) = 0;
    }
    INT(0xea8e80) = 100;
    RATE = 7;
    WAGE = 30;
    INT(0xea8e54) = 30;
    WORK = 7;
    WHY = 0;
    BYTE(0xeaa8d3) = 0;
}
void notice(int code) {
    value("notice=", code);
    say(" ");
}
void test_cases(void) {
    texts();
    INT(0xeaac28) = 1;
    RATE = 7;
    for (u32 i = 0; i < sizeof(tax) / 4; i++)
        INT(0xea1384 + 4 * i) = tax[i];
    for (u32 i = 0; i < sizeof(house) / 4; i++)
        INT(0x70cdcc + 4 * i) = house[i];
    sweep();
    say("Isolated display cases, cause 0 means no specific cause.\n");
    for (int cause = 0; cause <= 5; cause++) {
        WHY = cause;
        SENT = 1;
        panel();
        SENT = 0;
        panel();
    }
    say("Normal difficulty, 40 occupied Small Shanties, 360 people, 7% unemployed, wage at "
        "Kingdom rate.\n");
    init(2, 40, 40, 1);
    RATE = 25;
    tick();
    RATE = 0;
    tick();
    tick();
    tick();
    tick();
    say("Control, same city at 34 but no high-tax history.\n");
    init(2, 40, 34, 1);
    BYTE(0xeaa8d3) = 1;
    RATE = 0;
    tick();
    tick();
    tick();
    tick();
    say("Matched history with cause alone cleared after the tax cut.\n");
    init(2, 40, 40, 1);
    RATE = 25;
    tick();
    RATE = 0;
    WHY = 0;
    tick();
    tick();
    tick();
    tick();
    say("Additional simulation cases at the lower boundary.\n");
    init(2, 40, 1, 0);
    tick();
    init(2, 40, 1, 1);
    WORK = 30;
    tick();
    init(2, 40, 1, 1);
    WAGE = 20;
    tick();
    // 42 single-occupant huts and 38 full shanties, 384 people in total.
    init(2, 80, 1, 1);
    for (int i = 0; i < 42; ++i) {
        int h = 0x799ae0 + 0x108 * i;
        SHORT(h + 0x12) = 0;
        SHORT(h + 0x1c) = 1;
        FEED(i) = 0;
    }
    INT(0xea626c) = 384;
    BYTE(0xeaa8d3) = 1;
    tick();
    say("Zero due to tax alone, then remove all tax.\n");
    init(2, 40, 6, 1);
    RATE = 25;
    tick();
    RATE = 0;
    tick();
}
