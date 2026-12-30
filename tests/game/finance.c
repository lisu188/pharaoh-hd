#include "print.h"
#include "drawing.h"
#define CALL(a) ((void (*)(void))(a))()
#define MONEY INT(0xea6254)
#define LASTC INT(0xea8ed0)
#define CURC INT(0xea8ed4)
#define LASTEXP INT(0xea8ef4)
#define LASTNET INT(0xea8efc)
#define PREVINC INT(0xea8eec)
#define THISNET INT(0xea8f00)
#define RATING INT(0xeaa518)
#define DIR INT(0xeaa52c)
#define WHY INT(0xeaa680)
#define KINGDOM INT(0xeaa520)
#define TRIBUTE INT(0xeaa72c)
#define LOSS INT(0xea8ec8)
#define REQUEST INT(0xeaa99c)
static int all_rows;
// The value -1 requests a common festival at the price calculated by the game.
void init(int income, int wages, int building, int theft, int requests) {
    for (int i = 0; i < 0x49d8; i++)
        BYTE(0xea6248 + i) = 0;
    BYTE(0xea624a) = 1;
    INT(0xeaac28) = 1;
    INT(0xe39080) = 2;
    INT(0xe38ebc) = 1;
    INT(0x78d7bc) = -2400;
    SHORT(0x7848d8) = -2405;
    INT(0xea626c) = 2000;
    MONEY = 5000 + income - wages;
    INT(0xea8f04) = 5000;
    INT(0xea8e84) = income;
    INT(0xea8e5c) = wages;
    INT(0xeaa724) = 30 * 12;
    INT(0xea8e50) = INT(0xea8e54) = 30;
    INT(0xea8e44) = 7;
    INT(0xea8bbc) = 2;
    if (all_rows) {
        // Include exports, gifts, mined gold, imports, interest and salary.
        INT(0xea44d4 + 0x49d8) = 303;
        INT(0xea5cc8 + 0x49d8) = 211;
        INT(0xea6020 + 0x49d8) = 107;
        INT(0xea44dc + 0x49d8) = 191;
        INT(0xea44e4 + 0x49d8) = 41;
        INT(0xea4510 + 0x49d8) = 27;
        MONEY += 303 + 211 + 107 - 191 - 41 - 27;
    }
    // Book expenses using the original paired cash and expense instructions.
    if (building)
        ((void (*)(int, int))0x4e9680)(1, building);
    if (theft)
        ((void (*)(int))0x4929ac)(theft);
    if (requests > 0)
        ((void (*)(int))0x44c2ce)(requests);
    if (requests == -1) {
        INT(0xeaa73c) = 1;
        CALL(0x455366);
        CALL(0x40ab97);
    }
    INT(0xeaa694) = INT(0xea8ee4) = 3;
    RATING = 30;
    INT(0xeaa8f0) = 70;
    KINGDOM = 50;
    // Treasury refresh as issued by the game.
    CALL(0x40a179);
    value("  pre-roll income=", INT(0xea8ef0));
    value(" expenses=", INT(0xea8ef8));
    value(" net=", THISNET);
    value(" cash=", MONEY);
    value(" current tribute=", INT(0xeaa728));
    line();
    // Treasury block in the year-end caller and annual Kingdom update.
    CALL(0x45247f);
    ((void (*)(int))0x46e970)(1);
    CALL(0x40a179);
    value("  last-year wages=", INT(0xea8e64));
    value(" construction=", LASTC);
    value(" theft=", LOSS);
    value(" requests/festivals=", REQUEST);
    value(" tribute=", TRIBUTE);
    line();
    value("  income=", PREVINC);
    value(" row sum=", INT(0xea8e64) + LASTC + LOSS + REQUEST + TRIBUTE +
                           INT(0xea44e0 + 0x49d8) + INT(0xea44e8 + 0x49d8) +
                           INT(0xea4500 + 0x49d8));
    value(" expense total=", LASTEXP);
    value(" net=", LASTNET);
    value(" actual change=", MONEY - 5000);
    value(" closing cash=", MONEY);
    value(" Kingdom 50 -> ", KINGDOM);
    line();
}
void predict(void) {
    value("  construction last=", LASTC);
    value(" this=", CURC);
    value(" actual Prosperity 30 -> ", RATING);
    value("  direction 53/", 20 + DIR);
    say(" ");
    say(lookup(53, 20 + DIR));
    if (WHY)
        value(" explanation 53/", 20 + WHY);
    line();
}
void test_cases(void) {
    texts();
    say("Baseline\n");
    init(2000, 1500, 0, 0, 0);
    say("Theft only\n");
    init(2000, 1500, 0, 100, 0);
    say("Requests and Festivals only\n");
    init(2000, 1500, 0, 0, 600);
    say("Theft and requests\n");
    init(2000, 1500, 0, 100, 600);
    say("A common festival at 2,000 residents\n");
    init(2000, 1500, 0, 0, -1);
    say("Construction instead\n");
    init(2000, 1500, 700, 0, 0);
    say("Construction last year, varying this year's spending independently\n");
    init(1000, 700, 400, 0, 0);
    CALL(0x46e1e0);
    predict();
    ((void (*)(int, int))0x4e9680)(1, 200);
    CALL(0x46e410);
    predict();
    ((void (*)(int, int))0x4e9680)(1, 2);
    CALL(0x46e410);
    predict();
    say("Loss with no construction last year, varying this year's spending\n");
    init(600, 700, 0, 0, 0);
    CALL(0x46e1e0);
    predict();
    ((void (*)(int, int))0x4e9680)(1, 400);
    CALL(0x46e410);
    predict();
    say("All four income and seven pre-tribute expense rows populated\n");
    all_rows = 1;
    init(2000, 1500, 52, 30, 45);
}
