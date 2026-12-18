/** xorshift32 : 3 décalages + 3 XOR. Remplace java.util.Random / Math.random() (double + division). */
#pragma once
#include <cstdint>

namespace arcade {

class Rng {
 public:
  explicit constexpr Rng(uint32_t seed = 0x9E3779B9u) : s_(seed != 0 ? seed : 0x9E3779B9u) {}

  uint32_t next() {
    s_ ^= s_ << 13;
    s_ ^= s_ >> 17;
    s_ ^= s_ << 5;
    return s_;
  }
  bool nextBool() { return (next() >> 31) != 0; }
  /** Entier uniforme dans [0, n[ sans division (multiplication 32x32->64, "Lemire"). */
  uint32_t below(uint32_t n) { return static_cast<uint32_t>((static_cast<uint64_t>(next()) * n) >> 32); }
  /** Vrai avec une probabilité p = threshold / 65536  (remplace  Math.random() < p). */
  bool chance16(uint16_t threshold) { return (next() >> 16) < threshold; }

 private:
  uint32_t s_;
};

}  // namespace arcade
