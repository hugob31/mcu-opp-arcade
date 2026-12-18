#pragma once
#include <cstddef>
#include <cstdint>
#include <new>
#include "arcade/Game.hpp"
#include "arcade/Pong.hpp"
#include "arcade/Race.hpp"
#include "arcade/SpaceInvaders.hpp"

namespace arcade {

class GameHost {
 public:
  Game* create(GameType type, uint32_t seed, uint8_t option = 0) {
    destroy();
    switch (type) {
      case GameType::Pong: game_ = new (storage_) Pong(seed); break;
      case GameType::SpaceInvaders: game_ = new (storage_) SpaceInvaders(seed); break;
      case GameType::Race: game_ = new (storage_) Race(seed, option); break;
    }
    return game_;
  }

  void destroy() {
    if (game_ != nullptr) {
      game_->~Game();
      game_ = nullptr;
    }
  }

  Game* get() const { return game_; }

 private:
  static constexpr std::size_t kMaxPS =
      sizeof(Pong) > sizeof(SpaceInvaders) ? sizeof(Pong) : sizeof(SpaceInvaders);

 public:
  static constexpr std::size_t kStorageSize =
      kMaxPS > sizeof(Race) ? kMaxPS : sizeof(Race);

 private:
  alignas(std::max_align_t) unsigned char storage_[kStorageSize];
  Game* game_ = nullptr;
};

}  // namespace arcade