#include "arcade/SpaceInvaders.hpp"
#include "assets/Sprites.hpp"

namespace arcade {

SpaceInvaders::SpaceInvaders(uint32_t seed) : Game(GameType::SpaceInvaders, seed) {
  player_.x = 260;
  player_.y = 320;
  player_.w = 40;
  player_.h = 30;
  player_.sprite = &assets::kPlayer;
  enemies_.reset(cfg::kFieldW);
}

void SpaceInvaders::moveLeft() {
  if (isPlaying()) {
    player_.moveLeft();
    notify();
  }
}

void SpaceInvaders::moveRight() {
  if (isPlaying()) {
    player_.moveRight();
    notify();
  }
}

Bullet* SpaceInvaders::spawnBullet(int speed, int x, int y, const gfx::Sprite* sprite) {
  Bullet* b = bullets_.acquire();     // pool plein -> nullptr -> le tir est simplement ignoré
  if (b == nullptr) return nullptr;
  b->x = static_cast<int16_t>(x);
  b->y = static_cast<int16_t>(y);
  b->w = 5;
  b->h = 10;
  b->speed = static_cast<int8_t>(speed);
  b->sprite = sprite;
  return b;
}

void SpaceInvaders::shoot() {
  if (!isPlaying()) return;
  uint8_t mine = 0;
  bullets_.forEach([&](const Bullet& b) {
    if (b.alive && b.fromPlayer()) ++mine;
  });
  if (mine < 2) spawnBullet(-kBulletSpeed, player_.x + player_.w / 2 - 2, player_.y, &assets::kBulletPlayer);
}

void SpaceInvaders::step() {
  enemies_.move();

  // Un ennemi tire de temps en temps : Math.random() < 0.03  ->  1966/65536 (= 0,02999...)
  if (rng_.chance16(1966) && enemies_.any()) {
    const uint8_t idx = enemies_.nthAlive(static_cast<uint8_t>(rng_.below(enemies_.countAlive())));
    spawnBullet(kBulletSpeed - 3, enemies_.x(idx) + Enemies::kW / 2 - 2, enemies_.y(idx) + Enemies::kH,
                &assets::kBulletEnemy);
  }

  bullets_.forEach([](Bullet& b) { b.update(); });
  collisions();

  // Fin de partie. Java testait  e.collides(player) || e.y + e.h >= player.y  pour chaque alien vivant ;
  // la 2e condition englobe la 1re (collision => bas de l'alien > haut du joueur), il suffit donc de
  // regarder l'alien vivant le plus bas : 1 test au lieu de 18.
  if (enemies_.lowestBottom() >= player_.y) {
    lose("GAME OVER");
    return;
  }
  if (!enemies_.any()) {
    win("WIN !");
    return;
  }
  if (lives_ <= 0) {
    lose("GAME OVER");
    return;
  }
  notify();
}

void SpaceInvaders::collisions() {
  bullets_.forEach([&](Bullet& b) {
    if (!b.alive) {
      bullets_.release(&b);                    // Java : bullets.removeIf(b -> !b.isAlive())
      return;
    }
    if (!b.fromPlayer()) {
      if (b.collides(player_)) {
        b.kill();
        --lives_;
      }
    } else {
      enemies_.forEachAlive([&](uint8_t i, int ex, int ey) {
        if (!b.alive) return;                  // équivalent du "break" Java : un tir = un ennemi
        if (b.x < ex + Enemies::kW && b.x + b.w > ex && b.y < ey + Enemies::kH && b.y + b.h > ey) {
          enemies_.kill(i);
          b.kill();
          score_ += 10;
        }
      });
    }
    if (!b.alive) bullets_.release(&b);
  });
}

}  // namespace arcade
