/**
 * Couche graphique minimale (RGB565, 800x480) — "joint" entre le jeu et le matériel.
 *
 * Deux implémentations, choisies à l'édition de liens (zéro coût à l'exécution, pas de virtuelle) :
 *   - src/platform/stm32/Gfx_stm32.cpp : DMA2D + LTDC double-buffer, framebuffers en SDRAM
 *   - host_test/Gfx_host.cpp           : rasteriseur logiciel pour tests sur PC
 *
 * Les primitives "portables" (texte, contour) sont dans src/gfx/Draw.cpp.
 */
#pragma once
#include <cstdint>

namespace gfx {

using Color = uint16_t;  // RGB565

constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<Color>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

inline constexpr int kScreenW = 800;
inline constexpr int kScreenH = 480;

/** Image ARGB8888 (non pré-multipliée) stockée en flash, déjà à la taille d'affichage. */
struct Sprite {
  uint16_t w, h;
  const uint32_t* argb;
};

/** Rectangle de découpage [x0,x1) x [y0,y1) — équivalent du clipRect() Java. */
struct ClipRect {
  int x0, y0, x1, y1;
};
inline ClipRect gClip{0, 0, kScreenW, kScreenH};
inline void setClip(int x, int y, int w, int h) { gClip = {x, y, x + w, y + h}; }
inline void resetClip() { gClip = {0, 0, kScreenW, kScreenH}; }

// ---- Backend (une implémentation par plateforme) ---------------------------------------------
bool init();               ///< initialise écran + framebuffers. false = échec matériel
bool canDraw();            ///< true si un buffer arrière est disponible (flip précédent terminé)
void beginFrame();
void endFrame();           ///< termine le rendu et demande le basculement au prochain VSYNC
void fillRect(int x, int y, int w, int h, Color c);
void blit(const Sprite& s, int x, int y);   ///< blend alpha ARGB8888 -> RGB565
uint16_t* backBuffer();    ///< pointeur CPU vers le buffer arrière (attend la fin du DMA2D)

// ---- Portable (src/gfx/Draw.cpp) --------------------------------------------------------------
void rect(int x, int y, int w, int h, Color c);                       ///< contour 1 px
void text(int x, int y, const char* s, uint8_t scale, Color c);       ///< police 8x8 agrandie
void textOutlined(int x, int y, const char* s, uint8_t scale, Color c, Color outline);
int textWidth(const char* s, uint8_t scale);

}  // namespace gfx
