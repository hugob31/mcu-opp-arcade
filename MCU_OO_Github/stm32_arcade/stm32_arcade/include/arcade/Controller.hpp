#pragma once
#include <cstdint>
#include "arcade/Game.hpp"
#include "arcade/GameHost.hpp"
#include "arcade/Input.hpp"
#include "arcade/View.hpp"

namespace arcade {

class Controller {
 public:
  Controller(GameHost& host, View& view) : host_(host), view_(view) {}

  /** Observers branchés sur chaque nouvelle partie (View, LEDs...). */
  bool addGameObserver(Game::ChangeSignal::Slot s) { return observers_.connect(s); }
  void setMenuHook(Delegate<void()> h) { menuHook_ = h; }

  void begin();
  void tick(const InputFrame& in, uint32_t entropy);

  Game* game() const { return host_.get(); }
  bool inMenu() const { return scene_ == Scene::Menu; }

 private:
  enum class Scene : uint8_t { Menu, Playing };

  void startGame(GameType type, uint32_t seed);
  void enterMenu();
  void menuTick(const InputFrame& in, uint32_t entropy);
  void playTick(const InputFrame& in, uint32_t entropy);

  GameHost& host_;
  View& view_;
  Game::ChangeSignal observers_;
  Delegate<void()> menuHook_;
  Scene scene_ = Scene::Menu;
  uint8_t selected_ = 0;
  uint8_t circuit_ = 0;
  uint8_t wakeTicks_ = 0;
  uint8_t fireTicks_ = 0;
};

}  // namespace arcade