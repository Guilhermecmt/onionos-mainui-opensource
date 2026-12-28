/* SPDX-License-Identifier: GPL-3.0-only */
#include "suites.h"
#include "ui/rain.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const SDL_Color back = {1, 10, 5, 0}, trail = {31, 184, 90, 0}, head = {216, 255, 228, 0};

static SDL_Surface *surface(int w, int h, Uint32 alpha)
{
    SDL_Surface *made =
        SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, 0xff0000, 0xff00, 0xff, alpha);
    assert(made);
    return made;
}

static MainUIRain *open_on(SDL_Surface *background, SDL_Surface *glyphs)
{
    return mainui_rain_open(background, glyphs, back, trail, head, 82);
}

static void refuses(void)
{
    SDL_Surface *background = surface(640, 480, 0), *small = surface(320, 240, 0);
    SDL_Surface *glyphs = surface(48, 20, 0xff000000u), *tall = surface(48, 24, 0xff000000u);
    SDL_Surface *narrow = surface(15, 20, 0xff000000u), *opaque = surface(48, 20, 0);
    assert(!open_on(NULL, glyphs));
    assert(!open_on(background, NULL));
    assert(!open_on(small, glyphs));
    assert(!open_on(background, tall));
    assert(!open_on(background, narrow));
    assert(!open_on(background, opaque));
    mainui_rain_close(NULL);
    SDL_FreeSurface(background);
    SDL_FreeSurface(small);
    SDL_FreeSurface(glyphs);
    SDL_FreeSurface(tall);
    SDL_FreeSurface(narrow);
    SDL_FreeSurface(opaque);
}

static void falls(void)
{
    SDL_Surface *background = surface(640, 480, 0), *glyphs = surface(48, 20, 0xff000000u);
    const size_t size = (size_t)background->pitch * 480;
    assert(SDL_FillRect(glyphs, NULL, 0xffffffffu) == 0);
    MainUIRain *rain = open_on(background, glyphs);
    assert(rain);
    /* The glyphs were copied: theirs may go. */
    SDL_FreeSurface(glyphs);
    Uint8 *before = malloc(size);
    assert(before);
    Uint32 empty = SDL_MapRGB(background->format, back.r, back.g, back.b);
    for (int frame = 0; frame < 2000; frame++) {
        memcpy(before, background->pixels, size);
        mainui_rain_step(rain);
        const Uint32 *pixels = background->pixels;
        int lit = 0;
        for (int cell = 0; cell < 40 * 24; cell++) {
            lit += pixels[cell / 40 * 20 * (background->pitch / 4) + cell % 40 * 16] != empty;
        }
        assert(lit > 0 && lit < 40 * 24); /* never all dark, never all lit */
        assert(memcmp(before, background->pixels, size));
    }
    free(before);
    mainui_rain_close(rain);
    SDL_FreeSurface(background);
}

int mainui_suite_rain(void)
{
    refuses();
    falls();
    puts("Rain: refused surfaces and 2000 moving frames passed");
    return 0;
}
