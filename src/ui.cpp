#include <string.h>
#include "rsxutil.h"
#include "ui.h"

/* MajedSport PS3 home screen pass 1.
   Layout and palette follow the inspected APK's default Theme.Majed.Light.
   Match data, account/settings actions and playback are later milestones. */

static int focus_row = 0;       /* 0 = match filters, 1 = header controls */
static int filter_selected = 0;
static int header_selected = 0;

/* Exact Theme.Majed.Light colors from the APK inspection report. */
static const u32 BG          = 0x00F4EBDA;
static const u32 SURFACE     = 0x00FCF8F0;
static const u32 SURFACE_ALT = 0x00EBDDC2;
static const u32 ACCENT      = 0x00D0605E;
static const u32 ACCENT_SOFT = 0x00F7DDD7;
static const u32 OUTLINE     = 0x00E3D5BA;
static const u32 TEXT        = 0x002F2E30;
static const u32 MUTED       = 0x007C7469;
static const u32 WHITE       = 0x00FFFFFF;

/* 5x7 bitmap font: A-Z followed by 0-9. */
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
static int sw = 0, sh = 0, scale = 1;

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
        for (int col = 0; col < w; ++col) dst[col] = color;
    }
}

static void rounded_rect(int x, int y, int w, int h, int radius, u32 color)
{
    if (w <= 0 || h <= 0) return;
    if (radius < 1) { rect(x, y, w, h, color); return; }
    for (int row = 0; row < h; ++row) {
        int edge = row;
        if (h - 1 - row < edge) edge = h - 1 - row;
        int inset = edge < radius ? radius - edge : 0;
        rect(x + inset, y + row, w - 2 * inset, 1, color);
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
        if (c == '\n') { x = start_x; y += 9 * scale; continue; }
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c >= 'A' && c <= 'Z') {
            const unsigned char *g = font[c - 'A'];
            for (int col = 0; col < 5; ++col)
                for (int row = 0; row < 7; ++row)
                    if (g[col] & (1 << row))
                        rect(x + col * scale, y + row * scale, scale, scale, color);
        } else if (c >= '0' && c <= '9') {
            const unsigned char *g = font[26 + c - '0'];
            for (int col = 0; col < 5; ++col)
                for (int row = 0; row < 7; ++row)
                    if (g[col] & (1 << row))
                        rect(x + col * scale, y + row * scale, scale, scale, color);
        } else if (c == '-') {
            rect(x, y + 3 * scale, 5 * scale, scale, color);
        } else if (c == ':') {
            rect(x + 2 * scale, y + scale, scale, scale, color);
            rect(x + 2 * scale, y + 5 * scale, scale, scale, color);
        } else if (c == '.') {
            rect(x + 2 * scale, y + 6 * scale, scale, scale, color);
        } else if (c == '/') {
            for (int i = 0; i < 7; ++i)
                rect(x + (4 - i / 2) * scale, y + i * scale, scale, scale, color);
        }
        x += 6 * scale;
    }
}

static void centered_text(int cx, int y, const char *str, u32 color)
{
    int width = (int)strlen(str) * 6 * scale - scale;
    draw_text(cx - width / 2, y, str, color);
}

void ui_init(void)
{
    focus_row = 0;
    filter_selected = 0;
    header_selected = 0;
}

void ui_update(int left, int right, int up, int down, int cross, int circle)
{
    if (left || right) {
        int direction = right ? 1 : -1;
        if (focus_row == 0)
            filter_selected = (filter_selected + direction + 4) % 4;
        else
            header_selected = (header_selected + direction + 2) % 2;
    }
    if (up) focus_row = 1;
    if (down) focus_row = 0;
    if (circle) focus_row = 0;

    /* Cross actions are intentionally deferred until those pages exist. */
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

    const int margin = 64 * scale;

    /* Header and the APK's soft top glow. */
    rounded_rect(margin, 0, sw - margin * 2, 5 * scale, 2 * scale, ACCENT_SOFT);
    draw_text(margin, 27 * scale, "MAJED SPORT", TEXT);
    draw_text(margin, 49 * scale, "LIVE SPORTS AND FIXTURES", MUTED);

    int settings_w = 142 * scale, login_w = 112 * scale;
    int control_h = 42 * scale, controls_y = 25 * scale;
    int settings_x = sw - margin - settings_w;
    int login_x = settings_x - 14 * scale - login_w;

    rounded_rect(login_x, controls_y, login_w, control_h, 20 * scale, ACCENT_SOFT);
    centered_text(login_x + login_w / 2, controls_y + 17 * scale, "LOGIN", ACCENT);
    rounded_rect(settings_x, controls_y, settings_w, control_h, 20 * scale, SURFACE);
    outline(settings_x, controls_y, settings_w, control_h, OUTLINE);
    centered_text(settings_x + settings_w / 2, controls_y + 17 * scale, "SETTINGS", TEXT);

    if (focus_row == 1) {
        if (header_selected == 0)
            outline(login_x - 3 * scale, controls_y - 3 * scale,
                    login_w + 6 * scale, control_h + 6 * scale, ACCENT);
        else
            outline(settings_x - 3 * scale, controls_y - 3 * scale,
                    settings_w + 6 * scale, control_h + 6 * scale, ACCENT);
    }

    /* The APK calls this section "مباريات اليوم" (Today's matches). */
    draw_text(margin, 126 * scale, "TODAY'S MATCHES", TEXT);
    rounded_rect(margin, 151 * scale, 34 * scale, 3 * scale, scale, ACCENT);

    /* MainActivity.env: الكل / مباشر / القادمة / المنتهية. */
    const char *filters[4] = { "ALL", "LIVE", "UPCOMING", "FINISHED" };
    const int widths[4] = { 100, 108, 150, 142 };
    int filter_x = margin, filter_y = 178 * scale;
    int filter_h = 42 * scale, gap = 10 * scale;

    for (int i = 0; i < 4; ++i) {
        int w = widths[i] * scale;
        u32 fill = i == filter_selected ? ACCENT : SURFACE_ALT;
        u32 ink = i == filter_selected ? WHITE : MUTED;
        rounded_rect(filter_x, filter_y, w, filter_h, 20 * scale, fill);
        centered_text(filter_x + w / 2, filter_y + 17 * scale, filters[i], ink);
        if (focus_row == 0 && i == filter_selected)
            outline(filter_x - 3 * scale, filter_y - 3 * scale,
                    w + 6 * scale, filter_h + 6 * scale, ACCENT);
        filter_x += w + gap;
    }

    /* Empty state: no cached match list has been supplied to this build yet. */
    int panel_x = margin, panel_y = 258 * scale;
    int panel_w = sw - margin * 2, panel_h = 350 * scale;
    rounded_rect(panel_x, panel_y, panel_w, panel_h, 24 * scale, SURFACE);
    outline(panel_x, panel_y, panel_w, panel_h, OUTLINE);

    rounded_rect(sw / 2 - 25 * scale, panel_y + 72 * scale,
                 50 * scale, 50 * scale, 25 * scale, ACCENT_SOFT);
    rect(sw / 2 - 2 * scale, panel_y + 83 * scale, 4 * scale, 20 * scale, ACCENT);
    rect(sw / 2 - 2 * scale, panel_y + 108 * scale, 4 * scale, 4 * scale, ACCENT);

    centered_text(sw / 2, panel_y + 160 * scale, "NO MATCHES RIGHT NOW", TEXT);
    centered_text(sw / 2, panel_y + 188 * scale,
                  "TRY ANOTHER FILTER OR COME BACK LATER", MUTED);

    /* The APK hides Live Now and Channels when their data lists are empty.
       The phone bottom dock is also hidden in its TV layout. */
}
