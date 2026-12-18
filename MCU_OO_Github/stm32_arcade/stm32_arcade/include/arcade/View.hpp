#pragma once
#include <cstdint>
#include "arcade/Game.hpp"

namespace arcade {

class Pong;
class SpaceInvaders;
class Race;

class View {
 public:
  void showMenu(uint8_t selected, uint8_t circuit = 0);
  void showGame(const Game& g);

  /** Callback Observer : appelé par le modèle à chaque changement. */
  void onGameChanged(const Game&) { dirty_ = true; }

  bool needsRedraw() const { return dirty_; }
  void render();

  /** Durées (µs) du dernier tick et de la dernière frame, affichées en bas à droite. */
  void setProfile(uint32_t tickUs, uint32_t frameUs) {
    tickUs_ = tickUs;
    frameUs_ = frameUs;
  }

 private:
  enum class Scene : uint8_t { Menu, Game };

  void renderMenu();
  void renderGame();
  void drawChrome(const Game& g);
  void drawPong(const Pong& p);
  void drawInvaders(const SpaceInvaders& si);
  void drawRace(const Race& r);
  void drawStatus(const Game& g);
  void drawOverlay(const Game& g);

  Scene scene_ = Scene::Menu;
  uint8_t selected_ = 0;
  uint8_t circuit_ = 0;
  const Game* game_ = nullptr;
  bool dirty_ = true;
  uint8_t chromeFrames_ = 2;
  uint32_t tickUs_ = 0;
  uint32_t frameUs_ = 0;
};

}  // namespace arcade