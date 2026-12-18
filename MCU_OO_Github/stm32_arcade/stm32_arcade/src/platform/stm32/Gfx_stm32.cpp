/**
 * Backend graphique STM32H747I-DISCO : DMA2D + LTDC + SDRAM externe.
 *
 *  - 2 framebuffers RGB565 800x480 (768 000 octets chacun) en SDRAM : un affiché, un en cours de dessin
 *  - tout le travail "lourd" (aplats, blend alpha des sprites) est fait par le DMA2D, pas par le CPU
 *  - le basculement d'affichage est programmé au prochain VSYNC (HAL_LTDC_Reload) : pas de tearing,
 *    et le CPU n'attend jamais le balayage — il est prévenu par l'interruption "reload event"
 *  - le DMA2D est piloté par registres (HAL/BSP trop génériques pour ce besoin) en mode scrutation
 *    court : un job = ~12 écritures de registres puis START
 */
#include "gfx/Gfx.hpp"

#include "../../bsp/STM32H747I-DISCO/stm32h747i_discovery_lcd.h"
#include "stm32h7xx_hal.h"

namespace gfx {
namespace {

constexpr uint32_t kFbBytes = static_cast<uint32_t>(kScreenW) * kScreenH * 2u;
constexpr uint32_t kFbAddr[2] = {0xD0000000u, 0xD0000000u + kFbBytes};

constexpr uint32_t kModeBlend = 2u << 16;    // DMA2D_CR.MODE : mémoire->mémoire avec mélange
constexpr uint32_t kModeR2M = 3u << 16;      // registre->mémoire (remplissage)
constexpr uint32_t kCmRgb565 = 2u;           // codes CM de FGPFCCR/BGPFCCR/OPFCCR
constexpr uint32_t kCmArgb8888 = 0u;

volatile bool gFlipPending = false;          // vrai entre endFrame() et le VSYNC suivant
uint8_t gBack = 1;                           // index du buffer de dessin (l'autre est affiché)
volatile uint32_t gDma2dErrors = 0;          // compteurs de diagnostic (visibles au débogueur)
volatile uint32_t gDma2dTimeouts = 0;

inline void dma2dWait() {
  uint32_t guard = 4000000u;                 // garde-fou (~100 ms), jamais atteint : un job dure quelques ms au plus
  while ((DMA2D->CR & DMA2D_CR_START) != 0u) {
    if (--guard == 0u) {
      DMA2D->CR |= DMA2D_CR_ABORT;
      ++gDma2dTimeouts;
      break;
    }
  }
  if ((DMA2D->ISR & (DMA2D_ISR_TEIF | DMA2D_ISR_CEIF)) != 0u) {
    DMA2D->IFCR = DMA2D_IFCR_CTEIF | DMA2D_IFCR_CCEIF;
    ++gDma2dErrors;
  }
}

inline void dma2dStart() {
  __DSB();                                   // les écritures CPU (texte) doivent être visibles du DMA2D
  DMA2D->CR |= DMA2D_CR_START;
}

void dma2dFill(uint32_t dst, int w, int h, int strideBytesInPixels, Color c) {
  dma2dWait();
  DMA2D->CR = kModeR2M;
  DMA2D->OPFCCR = kCmRgb565;
  DMA2D->OCOLR = c;
  DMA2D->OMAR = dst;
  DMA2D->OOR = static_cast<uint32_t>(strideBytesInPixels - w);
  DMA2D->NLR = (static_cast<uint32_t>(w) << 16) | static_cast<uint32_t>(h);
  dma2dStart();
}

}  // namespace

bool init() {
  __HAL_RCC_DMA2D_CLK_ENABLE();
  // Initialise SDRAM (FMC), DSI, LTDC, panneau (NT35510 ou OTM8009A), couche 0 en RGB565 @ 0xD0000000
  if (BSP_LCD_InitEx(0, LCD_ORIENTATION_LANDSCAPE, LCD_PIXEL_FORMAT_RGB565, kScreenW, kScreenH) != BSP_ERROR_NONE)
    return false;

  const Color dark = rgb(30, 30, 35);
  for (uint32_t b = 0; b < 2; ++b) dma2dFill(kFbAddr[b], kScreenW, kScreenH, kScreenW, dark);
  dma2dWait();

  gBack = 1;                                  // le LTDC affiche déjà le buffer 0 (LCD_LAYER_0_ADDRESS)
  gFlipPending = false;
  if (BSP_LCD_DisplayOn(0) != BSP_ERROR_NONE) return false;
  BSP_LCD_SetBrightness(0, 100);
  return true;
}

bool canDraw() { return !gFlipPending; }

void beginFrame() {}

void endFrame() {
  dma2dWait();                                // le dernier job doit être terminé avant de montrer le buffer
  gFlipPending = true;
  HAL_LTDC_SetAddress_NoReload(&hlcd_ltdc, kFbAddr[gBack], 0);
  HAL_LTDC_Reload(&hlcd_ltdc, LTDC_RELOAD_VERTICAL_BLANKING);
  gBack ^= 1u;                                // le prochain rendu ira dans l'autre buffer (dispo au VSYNC)
}

uint16_t* backBuffer() {
  dma2dWait();                                // le CPU ne doit pas écrire pendant qu'un job DMA2D tourne
  return reinterpret_cast<uint16_t*>(kFbAddr[gBack]);
}

void fillRect(int x, int y, int w, int h, Color c) {
  const int x0 = x < gClip.x0 ? gClip.x0 : x;
  const int y0 = y < gClip.y0 ? gClip.y0 : y;
  const int x1 = (x + w) > gClip.x1 ? gClip.x1 : (x + w);
  const int y1 = (y + h) > gClip.y1 ? gClip.y1 : (y + h);
  if (x0 >= x1 || y0 >= y1) return;
  dma2dFill(kFbAddr[gBack] + 2u * static_cast<uint32_t>(y0 * kScreenW + x0), x1 - x0, y1 - y0, kScreenW, c);
}

void blit(const Sprite& s, int x, int y) {
  const int x0 = x < gClip.x0 ? gClip.x0 : x;
  const int y0 = y < gClip.y0 ? gClip.y0 : y;
  const int x1 = (x + s.w) > gClip.x1 ? gClip.x1 : (x + s.w);
  const int y1 = (y + s.h) > gClip.y1 ? gClip.y1 : (y + s.h);
  if (x0 >= x1 || y0 >= y1) return;
  const int cw = x1 - x0, ch = y1 - y0;
  const uint32_t dst = kFbAddr[gBack] + 2u * static_cast<uint32_t>(y0 * kScreenW + x0);

  dma2dWait();
  DMA2D->CR = kModeBlend;
  // Premier plan : le sprite (flash), ARGB8888, alpha propre à chaque pixel (AM = 00)
  DMA2D->FGMAR = reinterpret_cast<uint32_t>(s.argb + (y0 - y) * s.w + (x0 - x));
  DMA2D->FGOR = static_cast<uint32_t>(s.w - cw);
  DMA2D->FGPFCCR = kCmArgb8888;
  // Arrière-plan : le framebuffer lui-même, RGB565, rendu opaque (AM = 01, ALPHA = 0xFF)
  DMA2D->BGMAR = dst;
  DMA2D->BGOR = static_cast<uint32_t>(kScreenW - cw);
  DMA2D->BGPFCCR = kCmRgb565 | (1u << 16) | (0xFFu << 24);
  // Sortie : même adresse que l'arrière-plan
  DMA2D->OPFCCR = kCmRgb565;
  DMA2D->OMAR = dst;
  DMA2D->OOR = static_cast<uint32_t>(kScreenW - cw);
  DMA2D->NLR = (static_cast<uint32_t>(cw) << 16) | static_cast<uint32_t>(ch);
  dma2dStart();
}

}  // namespace gfx

// Appelé par HAL_LTDC_IRQHandler quand le rechargement des registres (changement d'adresse) a eu lieu au VSYNC.
extern "C" void HAL_LTDC_ReloadEventCallback(LTDC_HandleTypeDef*) { gfx::gFlipPending = false; }
