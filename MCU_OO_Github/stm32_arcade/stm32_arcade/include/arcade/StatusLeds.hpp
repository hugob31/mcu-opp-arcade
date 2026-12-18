/**
 * StatusLeds : second Observer du modèle (le premier est la View).
 * Montre que le patron Observer "léger" supporte plusieurs abonnés sans interface ni allocation.
 *   vert = en jeu, orange = pause/décompte, rouge = perdu, bleu = gagné.
 */
#pragma once
#include <cstdint>
#include "arcade/Game.hpp"
#include "platform/Platform.hpp"

namespace arcade {

class StatusLeds {
 public:
  void onGameChanged(const Game& g) {
    uint8_t m = 0;
    switch (g.state()) {
      case GameState::Play: m = g.isPlaying() ? kGreen : kOrange; break;
      case GameState::Pause: m = kOrange; break;
      case GameState::Lost: m = kRed; break;
      case GameState::Win: m = kBlue; break;
    }
    apply(m);
  }
  void onMenu() { apply(0); }

 private:
  static constexpr uint8_t kGreen = 1, kOrange = 2, kRed = 4, kBlue = 8;

  void apply(uint8_t m) {
    const uint8_t diff = static_cast<uint8_t>(m ^ mask_);
    if (diff == 0) return;                  // aucun accès GPIO tant que rien ne change
    if (diff & kGreen) platform::led(platform::Led::Green, m & kGreen);
    if (diff & kOrange) platform::led(platform::Led::Orange, m & kOrange);
    if (diff & kRed) platform::led(platform::Led::Red, m & kRed);
    if (diff & kBlue) platform::led(platform::Led::Blue, m & kBlue);
    mask_ = m;
  }
  uint8_t mask_ = 0;
};

}  // namespace arcade
