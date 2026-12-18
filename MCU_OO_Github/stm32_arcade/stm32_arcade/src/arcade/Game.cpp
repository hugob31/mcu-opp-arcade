#include "arcade/Game.hpp"

namespace arcade {

namespace {
// Littéraux en flash : "3", "2", "1" (Java : String.valueOf(seconds) à chaque seconde).
constexpr const char* kDigits[4] = {"", "1", "2", "3"};
}  // namespace

void Game::togglePlayPause() {
  if (state_ == GameState::Play) state_ = GameState::Pause;
  else if (state_ == GameState::Pause) state_ = GameState::Play;
  notify();
}

void Game::stopGame() {
  if (!isAlive()) return;
  lose("ARRET");
}

void Game::win(const char* msg) {
  state_ = GameState::Win;
  message_ = msg;
  notify();
}

void Game::lose(const char* msg) {
  state_ = GameState::Lost;
  message_ = msg;
  notify();
}

void Game::startCountdown(uint8_t seconds) {
  countdown_ = seconds;
  countdownMs_ = 0;
  message_ = kDigits[seconds & 3];
}

/** @return true tant que le décompte est en cours (le jeu ne doit pas avancer). */
bool Game::checkCountdown() {
  if (countdown_ == 0) return false;
  countdownMs_ = static_cast<uint16_t>(countdownMs_ + cfg::kTickMs);
  if (countdownMs_ >= 1000) {
    countdownMs_ = static_cast<uint16_t>(countdownMs_ - 1000);
    --countdown_;
    message_ = kDigits[countdown_ & 3];
    notify();
  }
  return countdown_ > 0;
}

void Game::gameLoop() {
  if (state_ != GameState::Play) return;
  if (checkCountdown()) return;
  step();
}

}  // namespace arcade
