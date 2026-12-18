/**
 * Entity : élément de base (Entity.java) réduit à une structure de données plate (POD, 12 octets sur Cortex-M : pointeurs 32 bits).
 *  - plus de classe de base virtuelle, plus d'Image/ImageIcon/cache HashMap : un simple pointeur vers un
 *    Sprite constant en flash ;
 *  - int16_t / uint8_t au lieu de int : économisent la RAM et le cache (le terrain tient dans 560x380) ;
 *  - dessin retiré du modèle : c'est le rôle de View (MVC strict, Entity.draw() n'existe plus).
 */
#pragma once
#include <cstdint>
#include "arcade/Config.hpp"
#include "gfx/Gfx.hpp"

namespace arcade {

struct Entity {
  int16_t x = 0;
  int16_t y = 0;
  uint8_t w = 20;
  uint8_t h = 20;
  bool alive = true;
  const gfx::Sprite* sprite = nullptr;

  int right() const { return x + w; }
  int bottom() const { return y + h; }
  /** 2 x centre : évite les demi-pixels (Entity.centerX() renvoyait un double). */
  int centerX2() const { return 2 * x + w; }
  void move(int dx, int dy) {
    x = static_cast<int16_t>(x + dx);
    y = static_cast<int16_t>(y + dy);
  }
  void kill() { alive = false; }

  /** Collision AABB, strictement identique à Entity.collides() Java. */
  bool collides(const Entity& e) const {
    if (!alive || !e.alive) return false;
    return x < e.x + e.w && x + w > e.x && y < e.y + e.h && y + h > e.y;
  }
};

/** Java "Sprite" : Entity déplaçable horizontalement dans le terrain (pas de 10 px). */
struct Pawn : Entity {
  void moveRight() {
    if (x + w + cfg::kPawnStep <= cfg::kFieldW) move(cfg::kPawnStep, 0);
  }
  void moveLeft() {
    if (x - cfg::kPawnStep >= 0) move(-cfg::kPawnStep, 0);
  }
};

}  // namespace arcade
