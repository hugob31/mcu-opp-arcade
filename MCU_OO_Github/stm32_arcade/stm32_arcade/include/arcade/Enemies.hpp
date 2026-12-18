/**
 * Enemies : groupe d'ennemis 6 colonnes x 3 lignes (Enemies.java).
 *
 * Java : List<Entity> de 18 objets ; move() recalcule min/max X par parcours puis déplace
 *        les 18 objets (3 parcours + 18 écritures par tick).
 * C++  : "formation" = UN offset (ox, oy) + UN masque de vie de 18 bits.
 *        La position d'un alien est calculée à la demande : origine + (col,ligne)*pas + offset.
 *        - move()            : O(1) (2 additions) ; min/max colonne via ctz/clz sur le masque
 *        - kill()            : 1 bit
 *        - countAlive()      : popcount (1 instruction)
 *        - alien le plus bas : clz sur le masque
 *        - mémoire           : 4 + 4 + 2 octets au lieu de 18 objets
 * Le comportement (vitesse, rebond, descente de 12 px) est strictement celui du Java.
 */
#pragma once
#include <cstdint>

namespace arcade {

class Enemies {
 public:
  static constexpr uint8_t kCols = 6;
  static constexpr uint8_t kRows = 3;
  static constexpr uint8_t kCount = kCols * kRows;   // 18
  static constexpr int kOriginX = 50, kOriginY = 30;
  static constexpr int kPitchX = 50, kPitchY = 40;
  static constexpr int kW = 30, kH = 20;
  static constexpr int kMargin = 10, kDrop = 12, kBaseSpeed = 2;

  void reset(int fieldWidth) {
    fieldWidth_ = static_cast<int16_t>(fieldWidth);
    alive_ = (1u << kCount) - 1u;
    ox_ = oy_ = 0;
    dir_ = 1;
  }

  /** Plus il reste peu d'ennemis, plus ils vont vite. */
  void move();

  uint8_t countAlive() const { return static_cast<uint8_t>(__builtin_popcount(alive_)); }
  bool any() const { return alive_ != 0; }
  bool isAlive(uint8_t i) const { return (alive_ >> i) & 1u; }
  void kill(uint8_t i) { alive_ &= ~(1u << i); }
  uint32_t aliveMask() const { return alive_; }

  static uint8_t colOf(uint8_t i) { return static_cast<uint8_t>(i % kCols); }
  static uint8_t rowOf(uint8_t i) { return static_cast<uint8_t>(i / kCols); }
  int x(uint8_t i) const { return kOriginX + colOf(i) * kPitchX + ox_; }
  int y(uint8_t i) const { return kOriginY + rowOf(i) * kPitchY + oy_; }

  /** Bas de l'alien vivant le plus bas, ou -1000 s'il n'en reste aucun. */
  int lowestBottom() const;

  /** Index du n-ième alien vivant (0 <= n < countAlive()). */
  uint8_t nthAlive(uint8_t n) const;

  /** f(index, x, y) pour chaque alien vivant — pour la View et les collisions. */
  template <typename F>
  void forEachAlive(F&& f) const {
    for (uint32_t m = alive_; m != 0; m &= m - 1) {
      const uint8_t i = static_cast<uint8_t>(__builtin_ctz(m));
      f(i, x(i), y(i));
    }
  }

 private:
  uint32_t alive_ = 0;
  int16_t ox_ = 0, oy_ = 0;
  int16_t fieldWidth_ = 560;
  int8_t dir_ = 1;
};

}  // namespace arcade
