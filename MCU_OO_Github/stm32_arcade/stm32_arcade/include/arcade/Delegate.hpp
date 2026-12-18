/**
 * Delegate : "std::function" sans allocation. 2 mots (pointeur de contexte + pointeur de fonction).
 *
 * Pourquoi pas std::function ?
 *  - elle peut allouer sur le tas dès que l'objet appelable dépasse son petit buffer interne ;
 *  - elle lève std::bad_function_call (incompatible avec -fno-exceptions, tire du code inutile) ;
 *  - sa taille et son appel (appel indirect + gestionnaire de type) sont moins prévisibles.
 * Ici : taille fixe (8 octets), appel = 1 branchement indirect, 100 % constexpr-friendly.
 */
#pragma once
#include <cstddef>

namespace arcade {

template <typename Sig>
class Delegate;

template <typename R, typename... A>
class Delegate<R(A...)> {
 public:
  constexpr Delegate() = default;

  /** Lie une méthode membre :  Delegate::bind<&View::onGameChanged>(&view) */
  template <auto Method, typename T>
  static constexpr Delegate bind(T* obj) {
    return Delegate(obj, [](void* ctx, A... a) -> R { return (static_cast<T*>(ctx)->*Method)(a...); });
  }

  /** Lie une fonction libre :  Delegate::bind<&maFonction>() */
  template <auto Func>
  static constexpr Delegate bind() {
    return Delegate(nullptr, [](void*, A... a) -> R { return Func(a...); });
  }

  constexpr explicit operator bool() const { return fn_ != nullptr; }
  R operator()(A... a) const { return fn_(ctx_, a...); }
  constexpr bool operator==(const Delegate& o) const { return ctx_ == o.ctx_ && fn_ == o.fn_; }

 private:
  using Fn = R (*)(void*, A...);
  constexpr Delegate(void* ctx, Fn fn) : ctx_(ctx), fn_(fn) {}
  void* ctx_ = nullptr;
  Fn fn_ = nullptr;
};

}  // namespace arcade
