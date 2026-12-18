#include "arcade/Pong.hpp"
#include "arcade/IntMath.hpp"
#include "assets/Sprites.hpp"

namespace arcade {

Pong::Pong(uint32_t seed) : Game(GameType::Pong, seed) {
  ball_.w = ball_.h = 15;
  ball_.sprite = &assets::kBall;
  paddle_.x = 240;
  paddle_.y = 320;
  paddle_.w = 80;
  paddle_.h = 15;
  paddle_.sprite = &assets::kPaddle;
  resetBall();
}

void Pong::resetBall() {
  ball_.x = 270;
  ball_.y = 100;
  speedX_ = rng_.nextBool() ? 3 : -3;
  speedY_ = 4;
}

void Pong::moveLeft() {
  if (isPlaying()) {
    paddle_.moveLeft();
    notify();
  }
}

void Pong::moveRight() {
  if (isPlaying()) {
    paddle_.moveRight();
    notify();
  }
}

void Pong::step() {
  ball_.move(speedX_, speedY_);

  // Murs : on replace la balle dans le terrain pour ne jamais rester "collée" au bord
  if (ball_.x <= 0) {
    ball_.x = 0;
    speedX_ = static_cast<int8_t>(speedX_ < 0 ? -speedX_ : speedX_);
  }
  const int maxX = cfg::kFieldW - ball_.w;
  if (ball_.x >= maxX) {
    ball_.x = static_cast<int16_t>(maxX);
    speedX_ = static_cast<int8_t>(speedX_ < 0 ? speedX_ : -speedX_);
  }
  if (ball_.y <= 0) {
    ball_.y = 0;
    speedY_ = static_cast<int8_t>(speedY_ < 0 ? -speedY_ : speedY_);
  }

  // Raquette (seulement quand la balle descend) : l'angle dépend de l'endroit touché
  if (speedY_ > 0 && ball_.collides(paddle_)) {
    speedY_ = static_cast<int8_t>(-speedY_);
    // Java : rel = (ball.cx - paddle.cx) / (paddle.w / 2.0) ; vx = round(rel * 5)
    // Avec c2 = 2*centre :  rel = (ball.c2 - paddle.c2) / paddle.w   -> arithmétique 100 % entière
    int vx = roundDiv(5 * (ball_.centerX2() - paddle_.centerX2()), paddle_.w);
    if (vx == 0) vx = speedX_ >= 0 ? 1 : -1;
    speedX_ = static_cast<int8_t>(vx);
    ball_.y = static_cast<int16_t>(paddle_.y - ball_.h);
    ++score_;
    if (score_ >= 5) {
      win("WIN !");
      return;
    }
  }

  // Balle perdue
  if (ball_.y >= 350) {
    --lives_;
    if (lives_ <= 0) {
      lose("GAME OVER");
      return;
    }
    resetBall();
    startCountdown(3);
  }
  notify();
}

}  // namespace arcade
