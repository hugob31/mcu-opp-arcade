#include "arcade/Enemies.hpp"

namespace arcade {

void Enemies::move() {
  if (alive_ == 0) return;

  // Colonnes occupées : on "replie" les 3 lignes de 6 bits par OU (ligne0 | ligne1 | ligne2).
  const uint32_t cols = (alive_ | (alive_ >> kCols) | (alive_ >> (2 * kCols))) & ((1u << kCols) - 1u);
  const int minCol = __builtin_ctz(cols);
  const int maxCol = 31 - __builtin_clz(cols);
  const int minX = kOriginX + minCol * kPitchX + ox_;
  const int maxRight = kOriginX + maxCol * kPitchX + kW + ox_;

  const int speed = kBaseSpeed + (kCount - countAlive()) / 5;   // identique au Java
  const int step = speed * dir_;
  const bool hitEdge = (dir_ > 0 && maxRight + step > fieldWidth_ - kMargin) ||
                       (dir_ < 0 && minX + step < kMargin);
  if (hitEdge) {
    dir_ = static_cast<int8_t>(-dir_);
    oy_ = static_cast<int16_t>(oy_ + kDrop);
  } else {
    ox_ = static_cast<int16_t>(ox_ + step);
  }
}

int Enemies::lowestBottom() const {
  if (alive_ == 0) return -1000;
  const int highestBit = 31 - __builtin_clz(alive_);
  const int row = highestBit / kCols;
  return kOriginY + row * kPitchY + kH + oy_;
}

uint8_t Enemies::nthAlive(uint8_t n) const {
  uint32_t m = alive_;
  while (n--) m &= m - 1;               // retire le bit de poids faible n fois
  return static_cast<uint8_t>(__builtin_ctz(m));
}

}  // namespace arcade
