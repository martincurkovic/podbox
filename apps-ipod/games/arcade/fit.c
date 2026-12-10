/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * The stretch of fit.h. Each panel pixel covers a little less than a game
 * pixel: inside one it takes its colour, across two it mixes them by how much
 * of each it covers, the mix pushed twice as far toward the larger part. That
 * keeps strokes close to one weight with less blur than a plain average.
 ****************************************************************************/
#include "config.h"
#include "system.h"
#include "lcd.h"
#include "games/arcade/fit.h"

#if ARCADE_STRETCH
/* A pixel with its channels apart, room above each to be summed in */
#define MASK 0x07e0f81fu

static inline uint32_t spread(unsigned pixel)
{
    uint32_t v = (uint16_t)_LCD_UNSWAP_COLOR((uint16_t)pixel);
    return (v | v << 16) & MASK;
}

static inline fb_data collapse(uint32_t s)
{
    return _LCD_UNSWAP_COLOR((uint16_t)(s | s >> 16));
}

/* w thirty-seconds of b, the rest a */
static inline uint32_t blend(uint32_t a, uint32_t b, unsigned w)
{
    return ((a * (32 - w) + b * w) >> 5) & MASK;
}

/* The first game pixel panel pixel i covers, and the next one's share of it;
 * rows and columns stretch alike, so one table serves both */
static uint8_t from[LCD_WIDTH], share[LCD_WIDTH];

static uint32_t palette[256];
/* Two game rows already stretched sideways, an even one and an odd one */
static uint32_t wide[2][LCD_WIDTH];
static int held[2];

void fit_palette(const uint32_t lut2[256])
{
    for (int i = 0; i < 256; i++)
        palette[i] = spread(lut2[i]);
}

void fit_begin(void)
{
    for (int i = 0; i < LCD_WIDTH; i++) {
        int s = i * 160 / LCD_WIDTH;
        int over = (i + 1) * 160 - (s + 1) * LCD_WIDTH;

        from[i] = s;
        if (over > 0) {
            int w = over * 32 / 160 * 2 - 16;
            share[i] = w < 0 ? 0 : w > 32 ? 32 : w;
        } else
            share[i] = 0;
    }
    held[0] = held[1] = -1;
}

/* Game row y stretched sideways: from the game's pixels px, or where that is
 * NULL from the framebuffer's top left */
static const uint32_t *row(int y, const uint8_t *px, const fb_data *fb,
                           int stride)
{
    static uint32_t in[160];
    uint32_t *out = wide[y & 1];

    if (held[y & 1] == y)
        return out;
    held[y & 1] = y;
    for (int x = 0; x < 160; x++)
        in[x] = px ? palette[px[y * 160 + x]] : spread(fb[y * stride + x]);
    for (int x = 0; x < LCD_WIDTH; x++) {
        unsigned s = from[x], w = share[x];

        out[x] = w ? blend(in[s], in[s + 1], w) : in[s];
    }
    return out;
}

static void draw_row(int dy, const uint8_t *px, fb_data *fb, int stride)
{
    int y = from[dy];
    unsigned w = share[dy];
    const uint32_t *a = row(y, px, fb, stride);
    const uint32_t *b = w ? row(y + 1, px, fb, stride) : a;
    fb_data *d = fb + (ARCADE_STRETCH_TOP + dy) * stride;

    for (int x = 0; x < LCD_WIDTH; x++)
        d[x] = collapse(w ? blend(a[x], b[x], w) : a[x]);
}

void fit_rows(const uint8_t *px, fb_data *fb, int stride, int first, int last)
{
    for (int dy = fit_top(first); dy < fit_end(last); dy++)
        draw_row(dy, px, fb, stride);
}

void fit_screen(unsigned bg)
{
    fb_data *fb = FBADDR(0, 0);
    int stride = (int)(FBADDR(0, 1) - FBADDR(0, 0));

    fit_begin();
    /* From the bottom up: no row is written before it has been read */
    for (int dy = ARCADE_STRETCH_H - 1; dy >= 0; dy--)
        draw_row(dy, NULL, fb, stride);
    lcd_set_foreground(bg);
    lcd_fillrect(0, 0, LCD_WIDTH, ARCADE_STRETCH_TOP);
    lcd_fillrect(0, ARCADE_STRETCH_TOP + ARCADE_STRETCH_H, LCD_WIDTH,
                 LCD_HEIGHT - ARCADE_STRETCH_TOP - ARCADE_STRETCH_H);
}
#endif /* ARCADE_STRETCH */
