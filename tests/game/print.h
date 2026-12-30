typedef signed char i8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short i16;
typedef unsigned int u32;
#define BYTE(a) (*(volatile u8 *)(a))
#define SHORT(a) (*(volatile u16 *)(a))
#define INT(a) (*(volatile int *)(a))
static inline void put(char c) { asm volatile("outb %0,$0xe9" ::"a"(c)); }
static inline void say(const char *s) {
    while (*s)
        put(*s++);
}
static inline void num(int n) {
    if (n < 0) {
        put('-');
        n = -n;
    }
    if (n >= 10)
        num(n / 10);
    put('0' + n % 10);
}
static inline void value(const char *s, int n) {
    say(s);
    num(n);
}
static inline void line(void) { put('\n'); }
