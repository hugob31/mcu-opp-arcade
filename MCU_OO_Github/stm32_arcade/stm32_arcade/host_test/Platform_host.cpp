#include "platform/Platform.hpp"
namespace platform {
static uint32_t gLeds = 0;
uint32_t ledMask() { return gLeds; }
void led(Led l, bool on) { gLeds = on ? (gLeds | (1u << (uint8_t)l)) : (gLeds & ~(1u << (uint8_t)l)); }
}  // namespace platform
