// Real x86 layout, image, clip and hit-test routines in the display VM.
#include "print.h"
#include "drawing.h"

#define CALL(a) ((void (*)(void))(a))()
#define WIDTH INT(0xe38db0)
#define HEIGHT INT(0xe38dac)
#define LEFT INT(0xd3b55c)
#define RIGHT INT(0xd3b558)
#define TOP INT(0xd3b554)
#define BOTTOM INT(0xd3b550)
#define OPEN INT(0xf53f64)
#define CLOSED INT(0xf53f60)
#define INSET INT(0x5d2a18)
#define MAP_TOP INT(0x5d2a1c)
#define MAP_BOTTOM INT(0x5d2a20)
// Keep the 16,588,800-byte UHD framebuffer above the art and external sprite cache.
#define FB 0x4000000
#ifdef PHARAOH_4K
#define HD_WIDTH 3840
#define HD_HEIGHT 2160
#else
#define HD_WIDTH 1920
#define HD_HEIGHT 1080
#endif
#define GRAPHICS 0xf55bb0
#define ASSETS 0x2c00000
#define IMAGE(n) (GRAPHICS + 0x180e48 + (n) * 64)
#define PIXEL(x, y) SHORT(FB + 2 * ((y) * WIDTH + (x)))
#define CHECK(expr) check(!!(expr), __LINE__)
#define SENTINEL 0x7c1f

static int hd;
static void check(int result, int source_line) {
    if (!result) {
        value("FAIL in display.c at line ", source_line);
        line();
        asm volatile("outl %0,$0xf4" ::"a"(1));
        for (;;)
            asm volatile("hlt");
    }
}

static void setup_graphics(void) {
    INT(0xe92e18) = FB;
    INT(0xe92e1c) = 0x2600000;
    INT(0xf55c64) = 68;
    INT(GRAPHICS + 0x30f5cc) = 2375;
    for (int header = ASSETS; INT(header);) {
        int first = INT(header), count = INT(header + 4);
        int records = header + 16;
        int pixels = records + 64 * count;
        for (int i = 0; i < count; ++i) {
            int image = IMAGE(first + i);
            for (int j = 0; j < 64; ++j)
                BYTE(image + j) = BYTE(records + 64 * i + j);
            INT(image) += pixels - INT(header + 8);
        }
        header = (pixels + INT(header + 12) + 3) & ~3;
    }
    // Link the panel, buttons, minimap sample and control groups.
    INT(GRAPHICS + 4 + 8 * 362) = 157;
    INT(GRAPHICS + 4 + 8 * 377) = 2305;
    INT(GRAPHICS + 4 + 8 * 379) = 2287;
    INT(GRAPHICS + 4 + 8 * 386) = 2362;
    INT(GRAPHICS + 4 + 8 * 387) = 2279;
    INT(GRAPHICS + 4 + 8 * 390) = 2353;
    INT(GRAPHICS + 4 + 8 * 405) = 2215;
    INT(0xf56884) = 1535;
    INT(0xf568dc) = 1535;
    // Give the original renderer and minimap the same deterministic test map.
    for (int i = 0; i < 231 * 457; ++i) {
        int tile = (i % 51000) + 1;
        INT(0x70e494 + 4 * i) = tile;
        BYTE(0xb67d1c + tile) = 0x40;
        INT(0xb7482c + 4 * tile) = 10 + (int)(((u32)tile * 2654435761u >> 16) % 10);
    }
    INT(0xf56f84) = 201;
    INT(0xf56f8c) = 335;
    INT(0xe94d9c) = 1;
    INT(0x78d7bc) = -2650;
    INT(0xea187c + 0x49d8) = 5000;
    INT(0xea1894 + 0x49d8) = 2600;
    texts();
    BYTE(0xe38dda) = 1;
    INT(0xeaac28) = 1;
}

// The original disk reader receives a one-based SG3 position minus one.
// Supply a bounded view of the corresponding previously verified test asset.
int read_pixels(const char *file, void *target, int size, int offset) {
    (void)file;
    int id = INT(0xd3b580);
    CHECK(id >= 67 && id <= 70);
    CHECK((int)target == 0x2600000);
    CHECK(offset + 1 == INT(IMAGE(id)) && size == INT(IMAGE(id) + 4));
    CHECK(size > 0 && size <= 1024 * 768 * 2);
    const u8 *source = (u8 *)(offset + 1);
    asm volatile("cld; rep movsb" : "+S"(source), "+D"(target), "+c"(size) : : "memory");
    return 1;
}

static void paint(int color) {
    int count = WIDTH * HEIGHT / 2;
    u32 *surface = (u32 *)FB;
    u32 packed = (u32)color * 0x10001u;
    asm volatile("cld; rep stosl" : "+D"(surface), "+c"(count) : "a"(packed) : "memory");
    INT(FB - 4) = 0x12345678;
    INT(FB + WIDTH * HEIGHT * 2) = 0x23456789;
}

static void boundaries(void) {
    CHECK(INT(FB - 4) == 0x12345678);
    CHECK(INT(FB + WIDTH * HEIGHT * 2) == 0x23456789);
}

static void dimensions(int w, int h) {
    CHECK(WIDTH == w && HEIGHT == h);
    CHECK(INT(0xe38d9c) == w && INT(0xe38d98) == h);
    CHECK(INT(0xe38d94) == w * 2 && INT(0xe38d8c) == w * h * 2);
    CHECK(INT(0xe38da8) == (w - 640) / 2 && INT(0xe38da4) == (h - 480) / 2);
    CHECK(LEFT == 0 && TOP == 0 && RIGHT == w && BOTTOM == h);
}

static void map_margins(int w) {
    CHECK(INSET == (w == 3840 ? 1328 : w == 1920 ? 368 : 16));
    CHECK(MAP_TOP == (w == 3840 ? 231 : 16));
    CHECK(MAP_BOTTOM == (w == 3840 ? 345 : 130));
}

// Record the actual drawing and menu calls, then hit every entry at
// its visible position using the original 43 button records.
static int panel_x, panel_y, heading, picker;
void name_panel(int x, int y, int w, int h) {
    CHECK(w == 26 && h == 28);
    panel_x = x;
    panel_y = y;
}
void name_label(int group, int index, int record, int color, int flag, int x, int y, int dx, int dy) {
    (void)color;
    CHECK(group == 197 && index == 0 && record == 0x5c4358 && flag == 0);
    CHECK(x + dx == panel_x + SHORT(record) && y + dy == panel_y);
    heading = 1;
}
void monument_picker(int x, int y, int count, int group) {
    CHECK(count > 0 && group == picker);
    CHECK(x == INT(0xe38da8) + 110 && y == INT(0xe38da4) + 140);
    picker = 0;
}

static void dialogs(void) {
    int left = INT(0xe38da8) + 110, top = INT(0xe38da4) + 30;
    panel_x = panel_y = heading = 0;
    CALL(0x520d00);
    CHECK(heading && panel_x == left && panel_y == top);
    int sx = INT(0xe38e34), sy = INT(0xe38e30);
    int screen = BYTE(0xe38dda), redraw = BYTE(0xe38dca);
    BYTE(0xe38dda) = 0x51;
    BYTE(0xe38dca) = 0;
    BYTE(0xe38e04) = 1; // left click
    for (int i = 0; i < 43; ++i) {
        int row = 0x5c4358 + 28 * i;
        INT(0xe38e34) = left + (SHORT(row) + SHORT(row + 4)) / 2;
        INT(0xe38e30) = top + (SHORT(row + 2) + SHORT(row + 6)) / 2;
        INT(0x6059fc) = -1;
        BYTE(0xe38e74) = 0;
        CHECK(((int (*)(void))0x4d81a1)() == i + 1);
        CHECK(INT(0x7056c8) == i + 1); // hover and click agree
        if (i == 42) {
            CHECK(BYTE(0xe38dda) == 0x36 && BYTE(0xe38dca)); // OK
        } else if (i == 0 || i == 21) {
            CHECK(INT(0x6059fc) == -1 && !BYTE(0xe38e74)); // column headings
        } else {
            CHECK(INT(0x6059fc) == i);
            const char *name = lookup(197, i);
            CHECK(name[0]);
            for (int j = 0;; ++j) {
                CHECK(j < 32 && BYTE(0xe38e74 + j) == (u8)name[j]);
                if (!name[j])
                    break;
            }
        }
    }
    BYTE(0xe38e04) = 0;
    BYTE(0xe38dda) = screen;
    BYTE(0xe38dca) = redraw;
    INT(0xe38e34) = sx;
    INT(0xe38e30) = sy;
    picker = 198;
    CALL(0x40cabf);
    CHECK(!picker);
    picker = 311;
    CALL(0x40cbe0);
    CHECK(!picker);
}

static void set_mode(int mode, int boot) {
    int w = mode == 1 ? 640 : mode == 2 ? 800 : hd ? HD_WIDTH : 1024;
    int h = mode == 1 ? 480 : mode == 2 ? 600 : hd ? HD_HEIGHT : 768;
    if (boot) {
        INT(0xe38e68) = mode;
        CALL(0x4cf982);
    } else {
        ((void (*)(int))0x4cfdc0)(mode);
    }
    dimensions(w, h);
    CHECK(INT(0xe38e68) == mode);
    CALL(0x51e930);
    map_margins(w);
    if (INT(0xe36c70)) // skip the uninitialized text case
        dialogs();
}

// The guest selects the dimensions. A simulated DirectDraw device accepts
// or rejects each successive 16-bit request to exercise the real fallback loop.
static int attempts, refusals;
static int __attribute__((stdcall)) request_mode(void *device, int w, int h, int depth) {
    CHECK(device && depth == 16 && attempts < 3);
    CHECK(w == (attempts == 0 ? (hd ? HD_WIDTH : 1024) : attempts == 1 ? 800 : 640));
    CHECK(h == (attempts == 0 ? (hd ? HD_HEIGHT : 768) : attempts == 1 ? 600 : 480));
    dimensions(w, h);
    map_margins(w);
    return attempts++ < refusals;
}

static void display_driver(void) {
    void *methods[22] = {0};
    void **device = methods;
    methods[21] = (void *)request_mode;
    for (refusals = 0; refusals <= 3; ++refusals) {
        set_mode(3, 0);
        attempts = 0;
        int result = ((int (*)(int, int, void *))0x426cca)(0, 0, &device);
        CHECK(result == (refusals < 3));
        CHECK(attempts == (refusals == 3 ? 3 : refusals + 1));
        CHECK(INT(0xe38e68) == 4 - attempts);
    }
    say("16-bit mode requests, both fallbacks and total refusal passed.\n");
}

static int hit(int x, int y) {
    INT(0xe38e34) = x;
    INT(0xe38e30) = y;
    CALL(0x406250);
    return INT(0x70569c);
}

typedef int(__attribute__((thiscall)) * DrawImage)(void *, int, int, int);
// Run the stock camera, tile traversal, diamond drawing and clipping.
static void terrain(int end, int rows, int cols) {
    INT(0xbca2bc) = 115 - cols / 2;
    INT(0xbca2c0) = (228 - rows / 2) & ~1;
    CALL(0x4dddc0);
    CHECK(LEFT == 0 && TOP == 0 && RIGHT == WIDTH && BOTTOM == HEIGHT);
    CHECK(INT(0x70e478) == INT(0xbca2bc) && INT(0x70e474) == INT(0xbca2c0));
    CHECK(INT(0xf55b84) == (cols + 7) * (rows + 14));
    int last = INT(0x70e430);
    boundaries();
    for (int y = 30; y < last; ++y) {
        CHECK(PIXEL(end, y) == SENTINEL);
        CHECK(PIXEL(WIDTH - 1, y) == SENTINEL);
        CHECK(PIXEL(0, y) != SENTINEL && PIXEL(end - 1, y) != SENTINEL);
    }
    for (int x = 0; x < end; ++x) {
        CHECK(PIXEL(x, 29) == SENTINEL);
        CHECK(PIXEL(x, 30) != SENTINEL && PIXEL(x, last - 1) != SENTINEL);
    }
}
static int pick(int x, int y) {
    INT(0xe38e34) = x;
    INT(0xe38e30) = y;
    return ((int (*)(int))0x430790)(0);
}

static void city_input(int rows, int cols) {
    int selected = 0;
    for (int row = 1; row < rows - 1; ++row) {
        for (int col = 1; col <= cols - (row % 2 == 0); ++col) {
            int x = col * 60 - (row % 2) * 30;
            int y = 30 + row * 15;
            int index = INT(0x70e478) + col + 231 * (INT(0x70e474) + row);
            CHECK(pick(x, y) == INT(0x70e494 + 4 * index));
            ++selected;
        }
    }
    CHECK(!pick(-1, 40) && !pick(cols * 60, 40) && !pick(30, 29));
    value("  city tile centers checked ", selected);
    line();
}

static void city(int collapsed) {
    int rows = HEIGHT == 2160   ? 143
               : HEIGHT == 1080 ? 71
               : HEIGHT == 768  ? 50
               : HEIGHT == 600  ? 39
                                : 31;
    int cols = WIDTH == 3840   ? 61
               : WIDTH == 1920 ? 29
               : WIDTH == 1024 ? 14
               : WIDTH == 800  ? 10
                               : 8;
    cols += 2 * collapsed;
    INT(0xf53f78) = collapsed;
    if (collapsed)
        CALL(0x4ddec0);
    else
        CALL(0x4ddf20);
    int end = collapsed ? CLOSED : OPEN;
    CHECK(INT(0x70e464) == cols && INT(0x70e460) == rows);
    CHECK(end == cols * 60 - 2 && INT(0x70e438) == end);
    CHECK(INT(0x70e430) == (rows - 1) * 15 + 30);
    CHECK(INT(0x70e430) <= HEIGHT);
    value("  grid ", cols);
    value(" x ", rows);
    value(" sidebar at ", end);
    value(" map bottom ", INT(0x70e430));
    line();

    paint(SENTINEL);
    terrain(end, rows, cols);
    city_input(rows, cols);
    CALL(0x51e990);
#ifdef CAPTURE
    if (WIDTH == HD_WIDTH && !collapsed) {
        const u8 *frame = (const u8 *)FB;
        int n = 2 * WIDTH * HEIGHT;
        asm volatile("cld; rep outsb" : "+S"(frame), "+c"(n) : "d"(0xe8) : "memory");
    }
#endif
    boundaries();
    for (int i = 0; i < 3; ++i) {
        int anchor = INT(0xf53dc4 - 4 * i);
        CHECK(hit(anchor + 1, 4) == i + 1);
        CHECK(hit(anchor + 64, 17) == i + 1);
        if (WIDTH >= 1024)
            CHECK(hit(anchor + 127, 17) == i + 1);
        CHECK(hit(anchor + 1, 18) == 0);
    }
    // Check the finished pixel output, including glyphs, decorations and controls.
    u32 checksum = 0;
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            checksum = checksum * 33u + PIXEL(x, y);
    value("  frame checksum ", checksum & 0x7fffffff);
    line();
    int gaps = 0;
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            if (PIXEL(x, y) == SENTINEL) {
                ++gaps;
                CHECK(x == end + 8 && y >= 30 && y < 50);
            }
    CHECK(gaps == (!hd && collapsed ? 20 : 0));
    if (hd && collapsed)
        for (int y = 30; y < 50; ++y)
            CHECK(PIXEL(end + 8, y) == PIXEL(end + 9, y));
    int cleared = hd ? 0 : WIDTH == 1024 ? 9 : 6;
    for (int y = HEIGHT - 10; y < HEIGHT; ++y)
        for (int x = 0; x < end; ++x)
            CHECK((PIXEL(x, y) == 0) == (y >= HEIGHT - cleared));
    value("  unpainted pixels ", gaps);
    value(" black rows ", cleared);
    line();
    if (WIDTH >= 1024) {
        int shift = WIDTH - 1024;
        CHECK(INT(0xf53dc4) == 493 + shift && INT(0xf53dc0) == 637 + shift &&
              INT(0xf53dbc) == 885 + shift);
        CHECK(hit(494 + shift, 5) == 1 && hit(638 + shift, 5) == 2 &&
              hit(886 + shift, 5) == 3);
        if (shift)
            CHECK(!hit(494, 5) && !hit(638, 5) && !hit(886, 5));
        for (int x = 0; x < WIDTH; ++x)
            CHECK(PIXEL(x, 6) != SENTINEL);
        for (int y = 480; y < HEIGHT; ++y) {
            CHECK(PIXEL(end + 10, y) != SENTINEL);
            CHECK(PIXEL(WIDTH - 1, y) != SENTINEL);
        }
        CHECK(PIXEL(end - 1, 650) != SENTINEL);
        // Only the last tile of the menu bar may contain the blank sidebar lip.
        if (WIDTH == 3840)
            for (int y = 23; y < 30; ++y)
                for (int x = 705; x < 5 * 705; ++x)
                    CHECK(PIXEL(x, y) == PIXEL(x % 705, y));
    }
}

// A 143-row camera can extend beyond the 111-pixel minimap. Use the
// stock origin calculation, including cameras that straddle the map edges.
static void minimap(void) {
    const int cameras[][2] = {{85, 156}, {75, 162}, {96, 204}, {50, 70}, {175, 280}};
    if (WIDTH != 3840)
        return;
    INT(0xf53f78) = 0;
    CALL(0x4ddf20);
    for (int editor = 0; editor <= 1; ++editor) {
        INT(0x605a3c) = INT(0x6fdc50) = editor;
        int left = OPEN + (editor ? 8 : 13), top = editor ? 36 : 59;
        for (unsigned i = 0; i < sizeof(cameras) / sizeof(cameras[0]); ++i) {
            INT(0x70e478) = cameras[i][0];
            INT(0x70e474) = cameras[i][1];
            for (int y = 0; y < 320; ++y)
                for (int x = OPEN - 64; x < WIDTH; ++x)
                    PIXEL(x, y) = SENTINEL;
            ((void (*)(int, int, int, int))0x43e810)(left, top, 73, 111);
            int x0 = left + 2 * (cameras[i][0] - INT(0x70e3dc));
            int y0 = top + cameras[i][1] - INT(0x70e3d8);
            int x1 = x0 + 122 - editor * 4, y1 = y0 + 143 - editor * 6;
            if (x0 < left)
                x0 = left;
            if (x1 > left + 146)
                x1 = left + 146;
            if (y0 < top)
                y0 = top;
            if (y1 > top + 111)
                y1 = top + 111;
            for (int y = 0; y < 320; ++y)
                for (int x = OPEN - 64; x < WIDTH; ++x) {
                    int outline = x >= x0 && x < x1 && y >= y0 && y < y1 &&
                                  (x == x0 || x == x1 - 1 || y == y0 || y == y1 - 1);
                    CHECK((PIXEL(x, y) == 0xe70b) == outline);
                }
            boundaries();
            dimensions(WIDTH, HEIGHT);
        }
    }
    INT(0x605a3c) = INT(0x6fdc50) = 0;
    say("Minimap outline stayed inside both city and editor panels.\n");
}

static void slide(void) {
    // The animation draws the collapsed panel first and clips the moving panel.
    // The game uses offsets 0..46 for one direction and 47..1 for the other.
    for (int direction = 0; direction <= 1; ++direction) {
        INT(0xf53f78) = direction;
        for (int frame = 0; frame < 47; ++frame) {
            INT(0xf53f7c) = frame;
            if (WIDTH == HD_WIDTH)
                for (int y = 480; y < HEIGHT; ++y)
                    for (int x = OPEN; x < OPEN + 162; ++x)
                        PIXEL(x, y) = SENTINEL;
            CALL(0x51fddd);
            boundaries();
            CHECK(RIGHT == WIDTH);
            if (WIDTH == HD_WIDTH) {
                int offset = INT(0x5f8260 + 4 * (direction ? 47 - frame : frame));
                int edge = OPEN + (offset > 120 ? 120 : offset);
                for (int y = 480; y < HEIGHT; ++y)
                    CHECK(PIXEL(edge + 10, y) != SENTINEL);
            }
        }
    }
    say("Both sidebar directions passed all 47 animation steps.\n");
}

static void map_input(int x, int y, int expected) {
    const int handlers[] = {0x407620, 0x407870, 0x4d9b20, 0x4da346, 0x4da7f5,
                            0x4dabda, 0x4db0a5, 0x4db5f1, 0x4dbb5e};
    INT(0xe38e34) = x;
    INT(0xe38e30) = y;
    BYTE(0xe38e00) = 1;
    BYTE(0xe38df7) = 1;
    for (int i = 0; i < 9; ++i) {
        int result = ((int (*)(int))0x407000)(handlers[i]);
        if (result != expected) {
            value("Handler ", i);
            value(" x ", x);
            value(" y ", y);
            value(" result ", result);
            line();
            CHECK(0);
        }
    }
    BYTE(0xe38e00) = 0;
    BYTE(0xe38df7) = 0;
}

static void map(void) {
    INT(0xf56db4) = 21;
    const u16 *original = (u16 *)INT(IMAGE(21));
    int w = WIDTH - 2 * INSET, h = HEIGHT - MAP_TOP - MAP_BOTTOM;
    CHECK(w > 0 && w < 1200 && h > 0 && h < 1600);
    if (WIDTH == 3840)
        CHECK(w == 1184 && h == 1584);
    for (int far = 0; far <= 1; ++far) {
        paint(SENTINEL);
        BYTE(0xe38dda) = 20 + far;
        // Exercise the independent keyboard/mouse panning clamp as well as drawing.
        INT(0x775910) = INT(0x77590c) = far ? 1599 : -20;
        CALL(0x442800);
        CHECK(INT(0x775910) == (far ? 1200 - w - 1 : 0));
        CHECK(INT(0x77590c) == (far ? 1600 - h - 1 : 0));
        INT(0x775910) = far ? 1599 : 0;
        INT(0x77590c) = far ? 1599 : 0;
        CALL(0x52f8b0);
        CHECK(INT(0xd3b574) == w && INT(0xd3b570) == h);
        CHECK(LEFT == INSET && TOP == MAP_TOP && RIGHT == WIDTH - INSET &&
              BOTTOM == HEIGHT - MAP_BOTTOM);
        int sx = INT(0xd3b56c), sy = INT(0xd3b568);
        CHECK(sx == (far ? 1200 - w - 1 : 0) && sy == (far ? 1600 - h - 1 : 0));
        CHECK(PIXEL(0, 0) == (WIDTH == HD_WIDTH ? 0 : SENTINEL));
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                CHECK(PIXEL(LEFT + x, TOP + y) == original[(sy + y) * 1200 + sx + x]);
        boundaries();
        map_input(LEFT, TOP, 1);
        map_input(LEFT - 1, TOP, 0);
        map_input(LEFT, TOP - 1, 0);
        map_input(RIGHT, TOP, 0);
        map_input(LEFT, BOTTOM, 0);
        map_input(RIGHT - 1, TOP, hd);
        map_input(LEFT, BOTTOM - 1, hd);
        map_input(RIGHT - 1, BOTTOM - 1, hd);
        map_input(LEFT + w / 2, TOP + h / 2, 1);
        map_input(w - 1, h - 1, w - 1 >= LEFT);
    }
    BYTE(0xe38dda) = 1;
    LEFT = TOP = 0;
    RIGHT = WIDTH;
    BOTTOM = HEIGHT;
    value("  Kingdom inset ", INSET);
    value(" viewport ", w);
    value(" x ", h);
    value(", nine input paths, right gap ", hd ? 0 : INSET);
    value(", bottom gap ", hd ? 0 : 16);
    line();
}

static void backdrop(void) {
    int x = (WIDTH - 1024) / 2, y = (HEIGHT - 768) / 2;
    DrawImage draw_image = (DrawImage)0x53e590;
    paint(SENTINEL);
    draw_image((void *)GRAPHICS, 67, 0, 0);
    CHECK(INT(0xd3b5e0) == x);
    CHECK(INT(0xd3b5dc) == y);
    const u16 *original = (u16 *)INT(IMAGE(67));
    for (int j = 0; j < HEIGHT; ++j) {
        for (int k = 0; k < WIDTH; ++k) {
            int inside = (k >= x && k < x + 1024 && j >= y && j < y + 768);
            int expected = inside ? original[(j - y) * 1024 + k - x] : 0;
            CHECK(PIXEL(k, j) == expected);
        }
    }
    boundaries();
    paint(SENTINEL);
    draw_image((void *)GRAPHICS, 69, 17, 29);
    CHECK(INT(0xd3b5e0) == 17 && INT(0xd3b5dc) == 29);
    CHECK(PIXEL(0, 0) == SENTINEL && PIXEL(17, 29) == SHORT(INT(IMAGE(69))));
    boundaries();
    value("Senate background matches every pixel at ", (WIDTH - 1024) / 2);
    value(", ", (HEIGHT - 768) / 2);
    say(". Smaller images retain their coordinates.\n");
}

static void editor(void) {
    paint(SENTINEL);
    INT(0x605a3c) = 1;
    INT(0xf53f78) = 0;
    CALL(0x4ddf20);
    CALL(0x51e990);
    boundaries();
    for (int y = 480; y < INT(0x70e430); ++y) {
        int start = y < 765 ? 480 : y < 795 ? 510 : 795;
        if (HEIGHT == 2160)
            start = y >= 1875 ? 1875 : 480 + (y - 480) / 279 * 279;
        CHECK(PIXEL(OPEN + 10, y) == SHORT(INT(IMAGE(70)) + 2 * ((y - start) * 162 + 10)));
    }
    INT(0x605a3c) = 0;
    say("Mission editor lower panel passed.\n");
}

// A loader can initialize the display before the text buffer is ready.
// Leave a customized or relocated menu entry alone.
static void label_guards(void) {
    int text = INT(0xe36c70);
    int directory = 0xe34c38 + 42 * 8;
    int start = INT(directory);
    char *label = lookup(42, 5);
    CHECK(label[0] == '1' && label[1] == '0');
    INT(0xe36c70) = 0;
    set_mode(3, 0);
    INT(0xe36c70) = text;
    INT(directory) = start + 1;
    set_mode(3, 0);
    CHECK(label[1] == '0');
    INT(directory) = start;
    label[0] = 'X';
    set_mode(3, 0);
    CHECK(label[0] == 'X' && label[1] == '0');
    label[0] = '1';
}

void test_cases(void) {
    asm volatile("mov $fixed_mode,%0" : "=r"(hd));
    setup_graphics();
    label_guards();
    char *cancel = lookup(42, 6);
    CHECK(cancel == lookup(42, 5) + 22 && cancel[0] == 'C');
    for (int mode = 1; mode <= 3; ++mode) {
        set_mode(mode, 1);
        set_mode(mode, 0);
        value("Startup and settings mode ", mode);
        value(" produce ", WIDTH);
        value(" x ", HEIGHT);
        value(", stride ", INT(0xe38d94));
        line();
        city(0);
        city(1);
        map();
    }
    slide();
    CHECK(lookup(42, 6) == cancel && cancel[0] == 'C');
    say("Display option is ");
    say(lookup(42, 5));
    line();
    backdrop();
    editor();
    minimap();
    display_driver();
    set_mode(2, 0);
    set_mode(1, 0);
    set_mode(3, 0);
    say("Name panel, 40 names, two headings, OK and both monument lists passed.\n");
    say("Mode changes, both sidebar positions, status clicks and borders passed.\n");
}
