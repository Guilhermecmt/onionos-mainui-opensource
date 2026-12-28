/* SPDX-License-Identifier: GPL-3.0-only */
#include "ui/rain.h"
#include <stdlib.h>
#include <string.h>

enum {
    CELL_W = 16,
    CELL_H = 20,
    COLUMNS = 40,
    ROWS = 24,
    LEVELS = 48
};

typedef struct {
    int head, speed, length, light; /* head and speed in 1/256 of a row */
} Drop;

struct MainUIRain {
    SDL_Surface *background;
    Uint8 *glyphs; /* count cells of CELL_W * CELL_H coverage bytes */
    int count;
    Uint32 seed;
    Drop drops[COLUMNS][2];
    Uint8 glyph[ROWS][COLUMNS];
    Uint32 shown[ROWS][COLUMNS]; /* what each cell was drawn with */
    Uint32 colors[3][256];       /* trail, below the head, head */
};

static int pick(MainUIRain *rain, int low, int high)
{
    Uint32 x = rain->seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rain->seed = x;
    return low + (int)(x % (Uint32)(high - low + 1));
}

static void restart(MainUIRain *rain, Drop *drop, bool far)
{
    drop->length = pick(rain, 9, 22);
    drop->speed = pick(rain, 45, 125); /* 4 to 12 rows a second */
    drop->light = far ? pick(rain, 90, 150) : pick(rain, 170, 256);
    drop->head = -256 * pick(rain, 1, far ? 40 : 22);
}

static void move(MainUIRain *rain)
{
    for (int c = 0; c < COLUMNS; c++) {
        for (int n = 0; n < 2; n++) {
            Drop *drop = &rain->drops[c][n];
            int before = drop->head >> 8;
            drop->head += drop->speed;
            int row = drop->head >> 8;
            if (row != before && row >= 0 && row < ROWS) {
                rain->glyph[row][c] = (Uint8)pick(rain, 0, rain->count - 1);
            }
            if (row - drop->length > ROWS) {
                restart(rain, drop, n);
            }
        }
    }
    for (int i = 0; i < 5; i++) {
        int row = pick(rain, 0, ROWS - 1), column = pick(rain, 0, COLUMNS - 1);
        rain->glyph[row][column] = (Uint8)pick(rain, 0, rain->count - 1);
    }
}

static void draw_cell(MainUIRain *rain, int row, int column, int light, int kind)
{
    const Uint8 *from = rain->glyphs + rain->glyph[row][column] * CELL_W * CELL_H;
    const Uint32 *colors = rain->colors[kind];
    int step = rain->background->pitch / 4;
    Uint32 *to = (Uint32 *)rain->background->pixels + row * CELL_H * step + column * CELL_W;
    if (!light) {
        for (int y = 0; y < CELL_H; y++, to += step) {
            for (int x = 0; x < CELL_W; x++) {
                to[x] = colors[0];
            }
        }
        return;
    }
    for (int y = 0; y < CELL_H; y++, to += step, from += CELL_W) {
        for (int x = 0; x < CELL_W; x++) {
            to[x] = colors[(from[x] * light) >> 8];
        }
    }
}

static void draw(MainUIRain *rain)
{
    for (int c = 0; c < COLUMNS; c++) {
        for (int r = 0; r < ROWS; r++) {
            int light = 0, kind = 0;
            for (int n = 0; n < 2; n++) {
                const Drop *drop = &rain->drops[c][n];
                int behind = drop->head - r * 256, length = drop->length * 256;
                if (behind < 0 || behind >= length) {
                    continue;
                }
                int value, is;
                if (behind < 256) {
                    value = behind; /* the head fades in where it falls */
                    is = 2;
                }
                else {
                    int left = (length - behind) / drop->length; /* 0..256 */
                    value = (left * left / 256 + left) / 2;
                    is = behind < 512 ? 1 : 0;
                }
                value = value * drop->light / 256;
                if (value > light) {
                    light = value;
                    kind = is;
                }
            }
            light = (light * LEVELS / 256) * 256 / LEVELS;
            Uint32 key =
                light ? 1u + rain->glyph[r][c] + ((Uint32)light << 8) + ((Uint32)kind << 20) : 0;
            if (key != rain->shown[r][c]) {
                rain->shown[r][c] = key;
                draw_cell(rain, r, c, light, kind);
            }
        }
    }
}

static Uint8 between(Uint8 from, Uint8 to, int part)
{
    return (Uint8)(from + (to - from) * part / 255);
}

MainUIRain *mainui_rain_open(SDL_Surface *background, SDL_Surface *glyphs, SDL_Color back,
                             SDL_Color trail, SDL_Color head, int light)
{
    if (!background || !glyphs || background->w != 640 || background->h != 480 ||
        background->format->BytesPerPixel != 4 || glyphs->format->BytesPerPixel != 4 ||
        !glyphs->format->Amask || glyphs->h != CELL_H || glyphs->w < CELL_W) {
        return NULL;
    }
    MainUIRain *rain = calloc(1, sizeof *rain);
    if (!rain) {
        return NULL;
    }
    rain->background = background;
    rain->count = glyphs->w / CELL_W;
    if (rain->count > 200) {
        rain->count = 200;
    }
    rain->seed = 0x9e3779b9u ^ SDL_GetTicks();
    rain->glyphs = malloc((size_t)rain->count * CELL_W * CELL_H);
    if (!rain->glyphs) {
        free(rain);
        return NULL;
    }
    for (int i = 0; i < rain->count; i++) {
        for (int y = 0; y < CELL_H; y++) {
            const Uint32 *row = (const Uint32 *)((const Uint8 *)glyphs->pixels + y * glyphs->pitch);
            for (int x = 0; x < CELL_W; x++) {
                rain->glyphs[(i * CELL_H + y) * CELL_W + x] =
                    (Uint8)((row[i * CELL_W + x] & glyphs->format->Amask) >>
                            glyphs->format->Ashift);
            }
        }
    }
    SDL_Color second = {between(trail.r, head.r, 90), between(trail.g, head.g, 90),
                        between(trail.b, head.b, 90), 0};
    const SDL_Color ends[3] = {trail, second, head};
    for (int kind = 0; kind < 3; kind++) {
        for (int i = 0; i < 256; i++) {
            /* The first glyphs stand out from the trail. */
            int bright = light + kind * 10 > 100 ? 100 : light + kind * 10;
            int part = i * bright / 100;
            rain->colors[kind][i] = SDL_MapRGB(
                background->format, between(back.r, ends[kind].r, part),
                between(back.g, ends[kind].g, part), between(back.b, ends[kind].b, part));
        }
    }
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLUMNS; c++) {
            rain->glyph[r][c] = (Uint8)pick(rain, 0, rain->count - 1);
            rain->shown[r][c] = 0xffffffffu;
        }
    }
    for (int c = 0; c < COLUMNS; c++) {
        restart(rain, &rain->drops[c][0], false);
        restart(rain, &rain->drops[c][1], true);
    }
    for (int i = 0; i < 260; i++) { /* already raining when it opens */
        move(rain);
    }
    draw(rain);
    return rain;
}

void mainui_rain_step(MainUIRain *rain)
{
    move(rain);
    draw(rain);
}

void mainui_rain_close(MainUIRain *rain)
{
    if (rain) {
        free(rain->glyphs);
        free(rain);
    }
}
