/**
 * Primitives graphiques PORTABLES (texte bitmap, contour). Elles écrivent directement dans le buffer arrière
 * par le CPU ; les aplats et sprites passent par le backend (DMA2D sur la carte).
 */
#include "gfx/Font8x8.hpp"
#include "gfx/Gfx.hpp"

namespace gfx {

namespace {

/** Remplissage CPU d'un rectangle (déjà découpé par gClip) dans le buffer arrière. */
void cpuFill(uint16_t* fb, int x, int y, int w, int h, Color c) {
  int x0 = x < gClip.x0 ? gClip.x0 : x;
  int y0 = y < gClip.y0 ? gClip.y0 : y;
  int x1 = (x + w) > gClip.x1 ? gClip.x1 : (x + w);
  int y1 = (y + h) > gClip.y1 ? gClip.y1 : (y + h);
  if (x0 >= x1 || y0 >= y1) return;
  for (int yy = y0; yy < y1; ++yy) {
    uint16_t* row = fb + yy * kScreenW;
    for (int xx = x0; xx < x1; ++xx) row[xx] = c;
  }
}

void drawString(uint16_t* fb, int x, int y, const char* s, uint8_t scale, Color c) {
  for (; *s != '\0'; ++s, x += 8 * scale) {
    unsigned ch = static_cast<unsigned char>(*s);
    if (ch < 32 || ch > 126) ch = '?';
    const uint8_t* glyph = kFont8x8[ch - 32];
    for (int row = 0; row < 8; ++row) {
      const uint8_t bits = glyph[row];
      // fusionne les pixels allumés consécutifs en un seul segment horizontal
      for (int col = 0; col < 8;) {
        if (!((bits >> col) & 1)) {
          ++col;
          continue;
        }
        int run = 1;
        while (col + run < 8 && ((bits >> (col + run)) & 1)) ++run;
        cpuFill(fb, x + col * scale, y + row * scale, run * scale, scale, c);
        col += run;
      }
    }
  }
}

}  // namespace

int textWidth(const char* s, uint8_t scale) {
  int n = 0;
  while (s[n] != '\0') ++n;
  return n * 8 * scale;
}

void text(int x, int y, const char* s, uint8_t scale, Color c) { drawString(backBuffer(), x, y, s, scale, c); }

void textOutlined(int x, int y, const char* s, uint8_t scale, Color c, Color outline) {
  uint16_t* fb = backBuffer();
  const int o = scale >= 8 ? 2 : 1;                      // contour blanc, comme drawMessages() Java
  for (int dy = -o; dy <= o; ++dy)
    for (int dx = -o; dx <= o; ++dx)
      if (dx != 0 || dy != 0) drawString(fb, x + dx, y + dy, s, scale, outline);
  drawString(fb, x, y, s, scale, c);
}

void rect(int x, int y, int w, int h, Color c) {
  fillRect(x, y, w, 1, c);
  fillRect(x, y + h - 1, w, 1, c);
  fillRect(x, y + 1, 1, h - 2, c);
  fillRect(x + w - 1, y + 1, 1, h - 2, c);
}

}  // namespace gfx
