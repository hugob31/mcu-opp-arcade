#pragma once
#include <cstdint>
namespace gfx {
/** Police bitmap 8x8, ASCII 32..126. Index = caractère - 32. Bit 0 = pixel le plus à gauche. */
extern const uint8_t kFont8x8[95][8];
}  // namespace gfx
