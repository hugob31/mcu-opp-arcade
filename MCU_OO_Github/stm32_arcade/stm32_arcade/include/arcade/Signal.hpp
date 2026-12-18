/**
 * Signal<void(Args...), N> : le patron Observer allégé.
 *
 * Java : Observable + List<Observer> (ArrayList -> tas) + interface Observer.update(Observable).
 * Ici  : tableau FIXE de N Delegates dans l'objet lui-même. Aucune allocation, pas d'interface,
 *        pas de copie de la liste à chaque notification (la copie Java protégeait contre un
 *        removeObserver() pendant la diffusion ; ici on documente simplement que c'est interdit).
 * Coût d'une émission : N appels indirects, N connu à la compilation.
 */
#pragma once
#include <cstdint>
#include "arcade/Delegate.hpp"

namespace arcade {

template <typename Sig, uint8_t N>
class Signal;

template <typename... A, uint8_t N>
class Signal<void(A...), N> {
 public:
  using Slot = Delegate<void(A...)>;

  /** false si la table est pleine ou si le slot est déjà connecté. */
  bool connect(Slot s) {
    for (uint8_t i = 0; i < count_; ++i)
      if (slots_[i] == s) return false;
    if (count_ >= N) return false;
    slots_[count_++] = s;
    return true;
  }

  bool disconnect(Slot s) {  // à ne pas appeler pendant emit()
    for (uint8_t i = 0; i < count_; ++i) {
      if (slots_[i] == s) {
        slots_[i] = slots_[--count_];
        return true;
      }
    }
    return false;
  }

  void clear() { count_ = 0; }
  uint8_t size() const { return count_; }

  void emit(A... a) const {
    for (uint8_t i = 0; i < count_; ++i) slots_[i](a...);
  }

 private:
  Slot slots_[N]{};
  uint8_t count_ = 0;
};

}  // namespace arcade
