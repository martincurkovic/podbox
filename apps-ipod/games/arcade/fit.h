/***************************************************************************
 * GNU General Public License (version 2+)
 *
 * The game's 160x120 screen on the panel: each dot 2x2 where that fits,
 * stretched to the width of a panel in between (the iPod Photo's 220x176),
 * else dot for dot.
 ****************************************************************************/
#ifndef ARCADE_FIT_H
#define ARCADE_FIT_H

#include <stdint.h>
#include "config.h"
#include "lcd.h"

#define ARCADE_STRETCH (LCD_WIDTH > 160 && LCD_WIDTH < 2 * 160)

#if ARCADE_STRETCH
/* Stretched, the picture's height and the rows of the panel above it */
#define ARCADE_STRETCH_H   (LCD_WIDTH * 3 / 4)
#define ARCADE_STRETCH_TOP ((LCD_HEIGHT - ARCADE_STRETCH_H) / 2)

/* The stretched picture's rows that game rows first to last show in: from
 * fit_top(first) up to, not including, fit_end(last) */
static inline int fit_top(int first)
{
    return first * LCD_WIDTH / 160;
}

static inline int fit_end(int last)
{
    return ((last + 1) * LCD_WIDTH + 159) / 160;
}

/* The colours fit_rows() reads game pixels through, as present() has them */
void fit_palette(const uint32_t lut2[256]);
/* The next rows come from a new frame */
void fit_begin(void);
/* Draws every panel row that game rows first to last show in */
void fit_rows(const uint8_t *px, fb_data *fb, int stride, int first, int last);
/* Stretches 160x120 drawn dot for dot at the top left over the panel, in
 * place, with the rows above and below in bg */
void fit_screen(unsigned bg);
#endif

#endif /* ARCADE_FIT_H */
