
#include <string.h>
#include "rsxutil.h"
#include "ui.h"

static int focus_row = 0;
static int filter_selected = 0;
static int nav_selected = 0;

static const u32 BG      = 0x000B1220;
static const u32 PANEL   = 0x00151F30;
static const u32 PANEL2  = 0x001B2940;
static const u32 WHITE   = 0x00F4F7FB;
static const u32 MUTED   = 0x0091A0B5;
static const u32 ORANGE  = 0x00FF6B35;
static const u32 GREEN   = 0x0028C58A;

static const unsigned char font[36][5] = {
    {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36},
    {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43},

    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x62,0x51,0x49,0x49,0x46}, {0x22,0x41,0x49,0x49,0x36},
    {0x18,0x14,0x12,0x7F,0x10}, {0x2F,0x49,0x49,0x49,0x31},
    {0x3E,0x49,0x49,0x49,0x32}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x26,0x49,0x49,0x49,0x3E}
};

static u32 *pixels = NULL;
static int sw = 0;
static int sh = 0;
static int scale = 1;

static void pixel(int x, int y, u32 color)
{
    if (pixels && x >= 0 && y >= 0 && x < sw && y < sh)
        pixels[y * sw + x] = color;
}

static void rect(int x, int y, int w, int h, u32 color)
{
    if (!pixels || w <= 0 || h <= 0) return;

    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > sw) w = sw - x;
    if (y + h > sh) h = sh - y;

    if (w <= 0 || h <= 0) return;

    for (int row = 0; row < h; ++row) {
        u32 *dst = pixels + (y + row) * sw + x;
        for (int col = 0; col < w; ++col)
            dst[col] = color;
    }
}

static void outline(int x, int y, int w, int h, u32 color)
{
    rect(x, y, w, scale, color);
    rect(x, y + h - scale, w, scale, color);
    rect(x, y, scale, h, color);
    rect(x + w - scale, y, scale, h, color);
}

static void draw_text(int x, int y, const char *str, u32 color)
{
    int start_x = x;

    while (*str) {
        char c = *str++;

        if (c == '\n') {
            x = start_x;
            y += 9 * scale;
            continue;
        }

        if (c >= 'a' && c <= 'z') c -= 32;

        if (c >= 'A' && c <= 'Z') {
            const unsigned char *g = font[c - 'A'];
            for (int col = 0; col < 5; ++col)
                for (int row = 0; row < 7; ++row)
                    if (g[col] & (1 << row))
                        rect(x + col * scale, y + row * scale,
                             scale, scale, color);
        } else if (c >= '0' && c <= '9') {
            const unsigned char *g = font[26 + c - '0'];
            for (int col = 0; col < 5; ++col)
                for (int row = 0; row < 7; ++row)
                    if (g[col] & (1 << row))
                        rect(x + col * scale, y + row * scale,
                             scale, scale, color);
        } else if (c == '-') {
            rect(x, y + 3 * scale, 5 * scale, scale, color);
        } else if (c == ':') {
            rect(x + 2 * scale, y + scale, scale, scale, color);
            rect(x + 2 * scale, y + 5 * scale, scale, scale, color);
        } else if (c == '.') {
            rect(x + 2 * scale, y + 6 * scale, scale, scale, color);
        } else if (c == '/') {
            for (int i = 0; i < 7; ++i)
                rect(x + (4 - i / 2) * scale, y + i * scale,
                     scale, scale, color);
        }

        x += 6 * scale;
    }
}

static void centered_text(int cx, int y, const char *str, u32 color)
{
    int len = (int)strlen(str);
    int width = len * 6 * scale - scale;
    draw_text(cx - width / 2, y, str, color);
}

void ui_init(void)
{
    focus_row = 0;
    filter_selected = 0;
    nav_selected = 0;
}

void ui_update(int left, int right, int up, int down,
               int cross, int circle)
{
    if (left) {
        if (focus_row == 0) filter_selected =
            (filter_selected + 3) % 4;
        else nav_selected = (nav_selected + 3) % 4;
    }

    if (right) {
        if (focus_row == 0) filter_selected =
            (filter_selected + 1) % 4;
        else nav_selected = (nav_selected + 1) % 4;
    }

    if (up) focus_row = 0;
    if (down) focus_row = 1;

    if (circle) {
        focus_row = 1;
        nav_selected = 0;
    }

    /* Cross currently selects the highlighted item.
       Content actions will be added in a later milestone. */
    (void)cross;
}

void ui_draw(void)
{
    pixels = get_framebuffer();
    sw = (int)display_width;
    sh = (int)display_height;

    if (!pixels || sw <= 0 || sh <= 0) return;

    scale = sw / 1280;
    if (scale < 1) scale = 1;

    rect(0, 0, sw, sh, BG);

    int margin = 48 * scale;
    int header_h = 82 * scale;

    /* Header */
    rect(0, 0, sw, header_h, PANEL);
    rect(margin, 22 * scale, 5 * scale, 38 * scale, ORANGE);
    draw_text(margin + 18 * scale, 24 * scale,
              "MAJEDSPORT", WHITE);
    draw_text(margin + 18 * scale, 43 * scale,
              "PS3 SPORTS HUB", MUTED);

    draw_text(sw - margin - 150 * scale, 33 * scale,
              "HOME", ORANGE);

    /* Page heading */
    draw_text(margin, 112 * scale, "MATCH CENTER", WHITE);
    draw_text(margin, 132 * scale,
              "YOUR SPORTS WORLD", MUTED);

    /* Filters */
    const char *filters[4] = {
        "ALL", "LIVE", "UPCOMING", "FINISHED"
    };

    int filter_y = 165 * scale;
    int filter_x = margin;
    int filter_w[4] = {
        100 * scale, 110 * scale, 170 * scale, 160 * scale
    };

    for (int i = 0; i < 4; ++i) {
        u32 bg = (i == filter_selected) ? ORANGE : PANEL2;
        rect(filter_x, filter_y, filter_w[i], 38 * scale, bg);

        if (focus_row == 0 && i == filter_selected)
            outline(filter_x, filter_y, filter_w[i],
                    38 * scale, WHITE);

        centered_text(filter_x + filter_w[i] / 2,
                      filter_y + 15 * scale,
                      filters[i], WHITE);
        filter_x += filter_w[i] + 12 * scale;
    }

    /* Three content panels */
    int card_y = 235 * scale;
    int card_h = 265 * scale;
    int gap = 18 * scale;
    int card_w = (sw - 2 * margin - 2 * gap) / 3;

    const char *titles[3] = {
        "LIVE NOW", "UPCOMING", "RECENT"
    };

    const char *subtitles[3] = {
        "LIVE MATCHES", "NEXT FIXTURES", "LATEST RESULTS"
    };

    for (int i = 0; i < 3; ++i) {
        int x = margin + i * (card_w + gap);

        rect(x, card_y, card_w, card_h, PANEL);
        outline(x, card_y, card_w, card_h, PANEL2);

        rect(x, card_y, card_w, 5 * scale,
             i == 0 ? GREEN : ORANGE);

        draw_text(x + 20 * scale, card_y + 24 * scale,
                  titles[i], WHITE);

        draw_text(x + 20 * scale, card_y + 48 * scale,
                  subtitles[i], MUTED);

        rect(x + 20 * scale, card_y + 78 * scale,
             card_w - 40 * scale, scale, PANEL2);

        centered_text(x + card_w / 2,
                      card_y + 132 * scale,
                      "NO DATA YET", MUTED);

        centered_text(x + card_w / 2,
                      card_y + 154 * scale,
                      "CONTENT WILL APPEAR HERE", MUTED);
    }

    /* Bottom navigation */
    int nav_y = sh - 88 * scale;
    rect(0, nav_y, sw, 88 * scale, PANEL);
    rect(0, nav_y, sw, scale, PANEL2);

    const char *nav[4] = {
        "HOME", "MATCHES", "CHANNELS", "PLAYER"
    };

    int nav_w = (sw - 2 * margin) / 4;

    for (int i = 0; i < 4; ++i) {
        int cx = margin + i * nav_w + nav_w / 2;
        u32 color = (i == nav_selected) ? ORANGE : MUTED;

        if (focus_row == 1 && i == nav_selected)
            rect(cx - 42 * scale, nav_y + 12 * scale,
                 84 * scale, 3 * scale, ORANGE);

        centered_text(cx, nav_y + 34 * scale,
                      nav[i], color);
    }

    centered_text(sw / 2, sh - 20 * scale,
                  "D-PAD NAVIGATE     X SELECT     O BACK",
                  MUTED);
}
