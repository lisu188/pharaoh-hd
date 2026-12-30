static inline void texts(void) {
    for (int i = 0; i < 1000; i++)
        INT(0xe34c38 + 8 * i) = INT(0x1500000 + 28 + 8 * i);
    INT(0xe36c70) = 0x1500000 + 8028;
}
static inline char *lookup(int group, int entry) {
    return ((char *(*)(int, int))0x4cc110)(group, entry);
}
static int groups[128], entries[128], calls;
void draw(int group, int idx) {
    if (calls < 128) {
        groups[calls] = group;
        entries[calls++] = idx;
    }
}
static inline void show(int i) {
    value(" [", groups[i]);
    value("/", entries[i]);
    say("]");
    char *t = lookup(groups[i], entries[i]);
    int j = 0;
    if (entries[i] >= 32) {
        say(" ");
        for (; j < 32 && t[j]; ++j) {
            if (t[j] != ' ' || t[j + 1])
                put(t[j]);
        }
        if (j == 32)
            say("...");
    }
}
