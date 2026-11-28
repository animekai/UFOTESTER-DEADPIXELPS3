#include "render.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace tf {

// Fuente 5x7 (mismo estilo que Mapper-PS3), con '/' y '.' añadidos.
static const uint8_t F57[42][5] = {
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43},{0x00,0x36,0x36,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x08,0x1C,0x3E,0x1C,0x08},{0x00,0x00,0x00,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x00,0x00,0x00,0x00,0x08}
};

static int gi(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + c - 'A';
    if (c >= 'a' && c <= 'z') return 10 + c - 'a';
    if (c == ':') return 36;
    if (c == '-') return 37;
    if (c == '+') return 38;
    if (c == '/') return 40;
    if (c == '.') return 41;
    return 39; // espacio
}

void fill(uint32_t *fb, uint32_t color)
{
    for (int i = 0; i < FB_W * FB_H; i++) fb[i] = color;
}

void rect(uint32_t *fb, int x, int y, int w, int h, uint32_t color)
{
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= FB_H) continue;
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < FB_W) fb[j * FB_W + i] = color;
        }
    }
}

void circle(uint32_t *fb, int cx, int cy, int r, uint32_t color)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r * r) rect(fb, cx + x, cy + y, 1, 1, color);
}

void ellipseFill(uint32_t *fb, int cx, int cy, int rx, int ry, uint32_t color)
{
    if (rx < 1 || ry < 1) return;
    for (int y = -ry; y <= ry; y++) {
        float t = 1.0f - (float)(y * y) / (float)(ry * ry);
        if (t < 0.0f) continue;
        int w = (int)(rx * sqrtf(t));
        rect(fb, cx - w, cy + y, 2 * w + 1, 1, color);
    }
}

void text(uint32_t *fb, int x, int y, int scale, const char *s, uint32_t color)
{
    for (int i = 0; s[i]; i++) {
        int g = gi(s[i]);
        for (int c = 0; c < 5; c++)
            for (int w = 0; w < 7; w++)
                if (F57[g][c] & (1 << w))
                    rect(fb, x + (i * 6 + c) * scale, y + w * scale, scale, scale, color);
    }
}

int textWidth(const char *s, int scale)
{
    int n = 0;
    while (s[n]) n++;
    return n * 6 * scale;
}

void randomTextCentered(uint32_t *fb, int y, int scale, const char *s,
                        const uint32_t *colors)
{
    int x = (FB_W - textWidth(s, scale)) / 2;
    for (int i = 0; s[i]; i++) {
        int g = gi(s[i]);
        uint32_t color = colors ? colors[i] : 0xFFFFFFFF;
        for (int c = 0; c < 5; c++)
            for (int w = 0; w < 7; w++)
                if (F57[g][c] & (1 << w))
                    rect(fb, x + (i * 6 + c) * scale, y + w * scale, scale, scale, color);
    }
}

void refreshLetterColors(uint32_t *colors, int count)
{
    for (int i = 0; i < count; i++) {
        uint32_t r = (uint32_t)(rand() & 0xFF);
        uint32_t g = (uint32_t)(rand() & 0xFF);
        uint32_t b = (uint32_t)(rand() & 0xFF);
        colors[i] = 0xFF000000 | (r << 16) | (g << 8) | b;
    }
}

static void drawFooter(uint32_t *fb, int pageIndex, int pageCount, const char *label)
{
    rect(fb, 0, 662, FB_W, 58, 0xFF081226);
    rect(fb, 0, 662, FB_W, 2, 0xFF2A4A70);
    text(fb, 24, 680, 3, "L1/R1: CAMBIAR PAGINA   SELECT+START: SALIR", 0xFFD0E6FF);
    char pageInfo[64];
    sprintf(pageInfo, "%s %02d/%02d", label, pageIndex + 1, pageCount);
    text(fb, 850, 680, 3, pageInfo, 0xFFFFDC3C);
}

struct Star { int x, y, speed, bright; };

static Star stars[180];
static bool starsReady = false;

static void initStars()
{
    uint32_t seed = 0xC0FFEEu;
    for (int i = 0; i < 180; i++) {
        seed = seed * 1664525u + 1013904223u;
        stars[i].x = (int)(seed % FB_W);
        seed = seed * 1664525u + 1013904223u;
        stars[i].y = 170 + (int)(seed % 470);
        seed = seed * 1664525u + 1013904223u;
        stars[i].speed = 1 + (int)(seed % 5);
        seed = seed * 1664525u + 1013904223u;
        stars[i].bright = (int)(seed % 3) == 0;
    }
    starsReady = true;
}

void drawUfoPage(uint32_t *fb, int targetFps, int pageIndex, int pageCount,
                 const uint32_t *letters, int64_t nowNs)
{
    fill(fb, 0xFF030816);
    if (!starsReady) initStars();

    uint64_t ms = (uint64_t)(nowNs / 1000000);
    for (int i = 0; i < 180; i++) {
        int64_t sx = (int64_t)stars[i].x - (int64_t)(ms * stars[i].speed / 20);
        sx %= FB_W;
        if (sx < 0) sx += FB_W;
        uint32_t col = stars[i].bright ? 0xFFC4DCFF : 0xFF4E719E;
        rect(fb, (int)sx, stars[i].y, stars[i].speed > 3 ? 2 : 1, 1, col);
    }

    int ufoX = (int)(((ms * FB_W) / 1000) % (FB_W + 400)) - 200; // 1280 px/s
    int ufoY = 430;
    ellipseFill(fb, ufoX - 130, ufoY + 8, 70, 5, 0xFF0B1C33);
    ellipseFill(fb, ufoX, ufoY + 10, 122, 22, 0xFF3C526B);
    ellipseFill(fb, ufoX, ufoY, 120, 30, 0xFF93AAC2);
    ellipseFill(fb, ufoX, ufoY - 20, 62, 40, 0xFF69DDF7);
    ellipseFill(fb, ufoX - 20, ufoY - 33, 20, 11, 0xFFD4FAFF);
    ellipseFill(fb, ufoX, ufoY + 31, 70, 8, 0xFF14263A);

    static const uint32_t lamps[6] = {
        0xFFFF3B3B, 0xFFFFCC33, 0xFF3BFF66, 0xFF33D5FF, 0xFFB455FF, 0xFFFF66C8
    };
    for (int i = -2; i <= 2; i++) {
        int idx = (i + 2 + (int)(ms / 80)) % 6;
        circle(fb, ufoX + i * 44, ufoY + 8, 7, lamps[idx]);
        circle(fb, ufoX + i * 44, ufoY + 8, 3, 0xFFFFFFFF);
    }

    randomTextCentered(fb, 18, 10, "UFO TEST", letters);
    text(fb, 30, 112, 3, "Arriba/Abajo: Cambiar Frecuencia", 0xFFA8D8FF);
    char current[64];
    sprintf(current, "Actual : %dfps", targetFps);
    text(fb, 30, 140, 3, current, 0xFF6FE0A0);

    drawFooter(fb, pageIndex, pageCount, "UFO TEST");
}

static void drawNoiseBox(uint32_t *fb, int x, int y)
{
    const int S = 128;
    static const uint32_t palette[8] = {
        0xFFFFFFFF, 0xFFFF0000, 0xFF00FF00, 0xFF0000FF,
        0xFFFFFF00, 0xFF00FFFF, 0xFFFF00FF, 0xFF000000
    };
    if (x < 0) x = 0;
    if (x > FB_W - S) x = FB_W - S;
    if (y < 0) y = 0;
    if (y > FB_H - S) y = FB_H - S;

    rect(fb, x - 3, y - 3, S + 6, S + 6, 0xFF4A4A4A);
    for (int j = 0; j < S; j++) {
        for (int i = 0; i < S; i++) {
            uint32_t color;
            int pick = rand() % 10;
            if (pick < 6) {
                color = palette[rand() % 8];
            } else {
                color = 0xFF000000 | ((uint32_t)(rand() & 0xFF) << 16) |
                        ((uint32_t)(rand() & 0xFF) << 8) | (uint32_t)(rand() & 0xFF);
            }
            fb[(y + j) * FB_W + (x + i)] = color;
        }
    }
}

void drawFixPage(uint32_t *fb, int bx1, int by1, int bx2, int by2,
                 int pageIndex, int pageCount, const uint32_t *letters)
{
    fill(fb, 0xFF000000);
    randomTextCentered(fb, 14, 7, "THE FIX OF THE", letters);
    randomTextCentered(fb, 80, 7, "DEAD PIXELS", letters + 14);
    text(fb, 30, 132, 3, "Stick IZQUIERDO -> caja IZQUIERDA", 0xFF9FD4FF);
    text(fb, 30, 158, 3, "Stick DERECHO   -> caja DERECHA", 0xFF9FD4FF);
    text(fb, 30, 184, 3, "Colocalas sobre el pixel muerto", 0xFF9FD4FF);
    drawFooter(fb, pageIndex, pageCount, "FIX DEAD PIXELS");

    // Las cajas se dibujan AL FINAL: pasan por encima de títulos y del pie.
    drawNoiseBox(fb, bx1, by1);
    drawNoiseBox(fb, bx2, by2);
}

} // namespace tf
