/**
 * Symboles de support exigés à l'édition de liens par newlib-nano et par le BSP.
 * Aucune allocation : le projet n'utilise ni malloc, ni new, ni printf (la pile et le .bss sont fixés
 * par le script d'édition de liens).
 */
#include <cstddef>
#include <cstdint>

#include "platform/Platform.hpp"
#include "stm32h7xx_hal.h"

extern "C" {

// __libc_init_array() appelle _init()/_fini() quand le crti.o du compilateur n'est pas lié (-nostartfiles).
__attribute__((weak)) void _init(void) {}
__attribute__((weak)) void _fini(void) {}

// Le BSP LCD mesure ses délais avec BSP_GetTick() (défini d'ordinaire dans stm32h747i_discovery.c, non utilisé ici).
int32_t BSP_GetTick(void) { return static_cast<int32_t>(HAL_GetTick()); }

}  // extern "C"

// Le destructeur "deleting" généré pour une classe à destructeur virtuel référence operator delete.
// Ici les jeux vivent dans un bloc statique (placement new + appel explicite du destructeur) : delete
// n'est donc JAMAIS appelé. On le définit en piège (LED rouge, 8 clignotements) plutôt que de laisser
// l'éditeur de liens embarquer malloc/free/_sbrk de newlib pour un code mort.
void operator delete(void*) noexcept { platform::fatal(8); }
void operator delete(void*, std::size_t) noexcept { platform::fatal(8); }
