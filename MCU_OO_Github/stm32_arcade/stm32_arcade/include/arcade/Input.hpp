#pragma once
#include <cstdint>

namespace arcade {

/** Touches logiques (joystick 5 directions de la carte + bouton Wake-up). */
enum Key : uint8_t {
  kLeft = 1 << 0,
  kRight = 1 << 1,
  kUp = 1 << 2,
  kDown = 1 << 3,
  kSel = 1 << 4,   // appui central du joystick
  kWake = 1 << 5,  // bouton B1 (PC13)
};

/** Photo des entrées pour UN tick (remplace les KeyEvent Java). */
struct InputFrame {
  uint8_t held = 0;      // touches actuellement maintenues
  uint8_t pressed = 0;   // fronts montants capturés depuis le tick précédent (par interruption EXTI)
  uint8_t released = 0;  // fronts descendants
};

}  // namespace arcade
