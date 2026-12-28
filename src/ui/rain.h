/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MAINUI_RAIN_H
#define MAINUI_RAIN_H
#include <SDL.h>
#include <stdbool.h>

/* A moving background, "code rain", for a theme whose config.json has a
 * "rain" object and skin/rain-glyphs.png: one row of 16x20 white glyphs on
 * transparency. It is drawn into the theme's background surface, so every
 * screen that draws the background shows it. UI thread only. */
typedef struct MainUIRain MainUIRain;

enum {
    MAINUI_RAIN_FRAME_MS = 40
};

/* back, trail and head: the empty background, the falling glyphs and the
 * first one. light: 1..100, how bright the glyphs get. NULL without memory
 * or with a surface or glyphs it cannot use. Owns neither surface. */
MainUIRain *mainui_rain_open(SDL_Surface *background, SDL_Surface *glyphs, SDL_Color back,
                             SDL_Color trail, SDL_Color head, int light);
/* Move by one frame and redraw what changed in the background. */
void mainui_rain_step(MainUIRain *rain);
void mainui_rain_close(MainUIRain *rain);
#endif
