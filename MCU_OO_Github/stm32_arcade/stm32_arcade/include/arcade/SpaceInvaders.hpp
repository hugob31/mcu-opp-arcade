#pragma once
#include "arcade/Enemies.hpp"
#include "arcade/Entity.hpp"
#include "arcade/Game.hpp"
#include "arcade/Pool.hpp"

namespace arcade {

/** Projectile. speed < 0 : tir du joueur (vers le haut) ; speed > 0 : tir ennemi. */
struct Bullet : Entity {
  int8_t speed = 0;
  bool fromPlayer() const { return speed < 0; }
  /** Avancé par la boucle du jeu (aucun Thread par balle, comme dans la version Java finale). */
  void update() {
    move(0, speed);
    if (y < -h || y > cfg::kFieldH) kill();
  }
};

class SpaceInvaders final : public Game {
 public:
  static constexpr uint8_t kMaxBullets = 16;
  using BulletPool = Pool<Bullet, kMaxBullets>;

  explicit SpaceInvaders(uint32_t seed);

  const Pawn& player() const { return player_; }
  const Enemies& enemies() const { return enemies_; }
  const BulletPool& bullets() const { return bullets_; }

  const char* title() const override { return "SPACE INVADERS"; }
  const char* help() const override {
    return "Joystick GAUCHE/DROITE : deplacer  |  SEL : tirer  |  WAKE : pause";
  }

  void moveLeft() override;
  void moveRight() override;
  void shoot() override;

 protected:
  void step() override;

 private:
  static constexpr int kBulletSpeed = 9;

  Bullet* spawnBullet(int speed, int x, int y, const gfx::Sprite* sprite);
  void collisions();

  Pawn player_;
  Enemies enemies_;
  BulletPool bullets_;
};

}  // namespace arcade
