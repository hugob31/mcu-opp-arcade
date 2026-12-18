/**
 * Pool<T, N> : pool d'objets statique (N <= 32) géré par UN masque de bits.
 *
 * Remplace  new Bullet(...) / bullets.add() / bullets.removeIf()  de la version Java :
 *  - acquire() : O(1)  (__builtin_ctz sur le masque des emplacements libres) — pas de malloc, pas de GC
 *  - release() : O(1)
 *  - parcours  : ne visite que les emplacements occupés (ctz + "m &= m-1")
 *  - mémoire   : N*sizeof(T) + 4 octets, résolue à la compilation, aucune fragmentation possible
 * Pool plein => acquire() renvoie nullptr : c'est à l'appelant de dégrader proprement (ex. ne pas tirer).
 */
#pragma once
#include <cstdint>

namespace arcade {

template <typename T, uint8_t N>
class Pool {
  static_assert(N > 0 && N <= 32, "Pool : 1..32 emplacements (masque 32 bits)");

 public:
  T* acquire() {
    const uint32_t freeMask = ~used_ & kAll;
    if (freeMask == 0) return nullptr;
    const unsigned i = static_cast<unsigned>(__builtin_ctz(freeMask));
    used_ |= (1u << i);
    items_[i] = T{};
    return &items_[i];
  }

  void release(T* p) { used_ &= ~(1u << static_cast<unsigned>(p - items_)); }
  void clear() { used_ = 0; }
  uint8_t size() const { return static_cast<uint8_t>(__builtin_popcount(used_)); }
  static constexpr uint8_t capacity() { return N; }

  /** f(T&) pour chaque objet occupé. f peut appeler release() sur l'objet courant. */
  template <typename F>
  void forEach(F&& f) {
    for (uint32_t m = used_; m != 0; m &= m - 1) f(items_[__builtin_ctz(m)]);
  }
  template <typename F>
  void forEach(F&& f) const {
    for (uint32_t m = used_; m != 0; m &= m - 1) f(items_[__builtin_ctz(m)]);
  }

 private:
  static constexpr uint32_t kAll = (N == 32) ? 0xFFFFFFFFu : ((1u << N) - 1u);
  T items_[N]{};
  uint32_t used_ = 0;
};

}  // namespace arcade
