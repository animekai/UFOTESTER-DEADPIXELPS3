#ifndef TEST_FIXERS_RENDER_H
#define TEST_FIXERS_RENDER_H

#include <stdint.h>

namespace tf {

enum { FB_W = 1280, FB_H = 720, MAX_LETTERS = 64 };

void fill(uint32_t *fb, uint32_t color);
void rect(uint32_t *fb, int x, int y, int w, int h, uint32_t color);
void circle(uint32_t *fb, int cx, int cy, int r, uint32_t color);
void ellipseFill(uint32_t *fb, int cx, int cy, int rx, int ry, uint32_t color);
void text(uint32_t *fb, int x, int y, int scale, const char *s, uint32_t color);
int textWidth(const char *s, int scale);
void randomTextCentered(uint32_t *fb, int y, int scale, const char *s,
                        const uint32_t *colors);
void refreshLetterColors(uint32_t *colors, int count);

void drawUfoPage(uint32_t *fb, int targetFps, int pageIndex, int pageCount,
                 const uint32_t *letters, int64_t nowNs);
void drawFixPage(uint32_t *fb, int bx1, int by1, int bx2, int by2,
                 int pageIndex, int pageCount, const uint32_t *letters);

} // namespace tf

#endif
