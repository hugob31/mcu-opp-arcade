/**
 * Entrées : joystick 5 directions (PK2..PK6, actifs à 0, pull-up) + bouton Wake-up (PC13, actif à 1).
 *
 * Deux mécanismes complémentaires :
 *   - INTERRUPTIONS EXTI sur les fronts : un appui est "verrouillé" dans un masque atomique avec anti-rebond
 *     matériel de 20 ms -> aucun appui court n'est perdu même entre deux ticks de jeu (30 ms)
 *   - LECTURE du niveau (GPIOK->IDR / GPIOC->IDR, 2 accès mémoire) à chaque tick pour les touches maintenues
 * poll() est appelée une fois par tick de jeu et ne bloque jamais.
 */
#include <atomic>

#include "platform/Platform.hpp"
#include "stm32h7xx_hal.h"

namespace platform {
namespace input {
namespace {

using arcade::Key;

constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kJoyPins = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6;

std::atomic<uint8_t> gLatch{0};        // appuis détectés par EXTI depuis le dernier poll()
uint32_t gLastPressMs[6] = {};
uint8_t gIsrHeld = 0;                  // niveau vu par l'ISR (pour détecter les fronts montants logiques)
uint8_t gPrevHeld = 0;

inline uint8_t readKeys() {
  const uint32_t k = ~GPIOK->IDR;      // joystick actif à 0
  uint8_t m = 0;
  if (k & GPIO_PIN_4) m |= Key::kLeft;
  if (k & GPIO_PIN_5) m |= Key::kRight;
  if (k & GPIO_PIN_6) m |= Key::kUp;
  if (k & GPIO_PIN_3) m |= Key::kDown;
  if (k & GPIO_PIN_2) m |= Key::kSel;
  if (GPIOC->IDR & GPIO_PIN_13) m |= Key::kWake;   // B1 actif à 1
  return m;
}

}  // namespace

void init() {
  __HAL_RCC_GPIOK_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  GPIO_InitTypeDef g = {};
  g.Pin = kJoyPins;
  g.Mode = GPIO_MODE_IT_RISING_FALLING;
  g.Pull = GPIO_PULLUP;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOK, &g);

  g.Pin = GPIO_PIN_13;
  g.Mode = GPIO_MODE_IT_RISING_FALLING;
  g.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &g);

  const IRQn_Type irqs[] = {EXTI2_IRQn, EXTI3_IRQn, EXTI4_IRQn, EXTI9_5_IRQn, EXTI15_10_IRQn};
  for (IRQn_Type irq : irqs) {
    HAL_NVIC_SetPriority(irq, 5, 0);   // plus prioritaire que LTDC/SysTick (15), jamais bloquant
    HAL_NVIC_EnableIRQ(irq);
  }
  gIsrHeld = gPrevHeld = readKeys();
}

arcade::InputFrame poll() {
  arcade::InputFrame f;
  f.pressed = gLatch.exchange(0, std::memory_order_acq_rel);
  f.held = readKeys();
  f.released = static_cast<uint8_t>(gPrevHeld & ~f.held);
  gPrevHeld = f.held;
  return f;
}

/** Corps de l'ISR : quelques dizaines de cycles, aucune boucle non bornée. */
void onEdge() {
  const uint8_t keys = readKeys();
  const uint32_t now = HAL_GetTick();
  const uint8_t rising = static_cast<uint8_t>(keys & ~gIsrHeld);
  for (uint8_t bit = 0; bit < 6; ++bit) {
    if ((rising >> bit) & 1u) {
      if (now - gLastPressMs[bit] >= kDebounceMs) {
        gLatch.fetch_or(static_cast<uint8_t>(1u << bit), std::memory_order_acq_rel);
        gLastPressMs[bit] = now;
      }
    }
  }
  gIsrHeld = keys;
}

}  // namespace input
}  // namespace platform

// Callback HAL commun à toutes les lignes EXTI (appelé depuis les *_IRQHandler de Interrupts.cpp).
extern "C" void HAL_GPIO_EXTI_Callback(uint16_t) { platform::input::onEdge(); }
