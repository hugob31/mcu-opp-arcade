/**
 * Interface plateforme : tout ce qui touche au matériel passe par ici.
 * Implémentations : src/platform/stm32/ (carte) et host_test/Platform_host.cpp (PC).
 */
#pragma once
#include <cstdint>
#include "arcade/Input.hpp"

namespace platform {

enum class Led : uint8_t { Green, Orange, Red, Blue };   // LD1..LD4 de la carte (PI12..PI15, actives à 0)

void init();                       ///< horloges, MPU, caches, GPIO, écran — ne rend la main qu'une fois prêt
uint32_t millis();                 ///< ms depuis le démarrage (SysTick)
uint32_t cycles();                 ///< compteur de cycles CPU (DWT->CYCCNT), pour profiler
uint32_t cyclesPerMicro();         ///< fréquence CPU en MHz
uint32_t entropy();                ///< graine pseudo-aléatoire (instant d'appui humain)
void sleepUntilInterrupt();        ///< WFI : le CPU dort jusqu'à la prochaine interruption
void led(Led l, bool on);
[[noreturn]] void fatal(uint8_t blinkCount);   ///< erreur irrécupérable : clignote la LED rouge

namespace input {
void init();
arcade::InputFrame poll();         ///< à appeler UNE fois par tick de jeu
}  // namespace input

}  // namespace platform
