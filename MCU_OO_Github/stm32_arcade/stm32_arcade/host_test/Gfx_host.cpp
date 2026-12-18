// Backend graphique LOGICIEL pour les tests sur PC : même API que Gfx_stm32.cpp (DMA2D).
#include <cstdio>
#include <cstring>
#include "gfx/Gfx.hpp"

namespace gfx {
namespace {
uint16_t gFb[kScreenW * kScreenH];

inline void unpack(uint16_t c, int& r, int& g, int& b) {
  r = (c >> 11) & 31; r = (r << 3) | (r >> 2);
  g = (c >> 5) & 63;  g = (g << 2) | (g >> 4);
  b = c & 31;         b = (b << 3) | (b >> 2);
}
}  // namespace

bool init() { return true; }
bool canDraw() { return true; }
void beginFrame() {}
void endFrame() {}
uint16_t* backBuffer() { return gFb; }

void fillRect(int x, int y, int w, int h, Color c) {
  int x0 = x < gClip.x0 ? gClip.x0 : x, y0 = y < gClip.y0 ? gClip.y0 : y;
  int x1 = (x + w) > gClip.x1 ? gClip.x1 : (x + w), y1 = (y + h) > gClip.y1 ? gClip.y1 : (y + h);
  for (int yy = y0; yy < y1; ++yy)
    for (int xx = x0; xx < x1; ++xx) gFb[yy * kScreenW + xx] = c;
}

void blit(const Sprite& s, int x, int y) {
  int x0 = x < gClip.x0 ? gClip.x0 : x, y0 = y < gClip.y0 ? gClip.y0 : y;
  int x1 = (x + s.w) > gClip.x1 ? gClip.x1 : (x + s.w), y1 = (y + s.h) > gClip.y1 ? gClip.y1 : (y + s.h);
  for (int yy = y0; yy < y1; ++yy)
    for (int xx = x0; xx < x1; ++xx) {
      const uint32_t p = s.argb[(yy - y) * s.w + (xx - x)];
      const int a = p >> 24, fr = (p >> 16) & 255, fg = (p >> 8) & 255, fb = p & 255;
      int br, bg, bb;
      unpack(gFb[yy * kScreenW + xx], br, bg, bb);
      const int r = (fr * a + br * (255 - a)) / 255, g = (fg * a + bg * (255 - a)) / 255,
                b = (fb * a + bb * (255 - a)) / 255;
      gFb[yy * kScreenW + xx] = rgb(r, g, b);
    }
}

void hostClear(Color c) { for (auto& p : gFb) p = c; }

void hostDumpPPM(const char* path) {
  FILE* f = std::fopen(path, "wb");
  std::fprintf(f, "P6\n%d %d\n255\n", kScreenW, kScreenH);
  for (int i = 0; i < kScreenW * kScreenH; ++i) {
    int r, g, b;
    unpack(gFb[i], r, g, b);
    unsigned char px[3] = {(unsigned char)r, (unsigned char)g, (unsigned char)b};
    std::fwrite(px, 1, 3, f);
  }
  std::fclose(f);
}
}  // namespace gfx
