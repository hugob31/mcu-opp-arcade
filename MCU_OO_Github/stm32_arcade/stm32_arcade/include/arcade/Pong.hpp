#pragma once
#include "arcade/Entity.hpp"
#include "arcade/Game.hpp"

namespace arcade {

class Pong final : public Game {
 public:
  explicit Pong(uint32_t seed);

  const Entity& ball() const { return ball_; }
  const Pawn& paddle() const { return paddle_; }

  const char* title() const override { return "PONG"; }
  const char* help() const override { return "Joystick GAUCHE/DROITE : raquette  |  WAKE : pause"; }

  void moveLeft() override;
  void moveRight() override;

 protected:
  void step() override;

 private:
  void resetBall();

  Entity ball_;
  Pawn paddle_;
  int8_t speedX_ = 0;
  int8_t speedY_ = 0;
};

}  // namespace arcade
