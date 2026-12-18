#include "arcade/Controller.hpp"

namespace arcade {

void Controller::begin() { enterMenu(); }

void Controller::startGame(GameType type, uint32_t seed) {
  Game* g = host_.create(type, seed, circuit_);  // GameFactory.createGame() Java -> placement new, sans tas
  g->onChange() = observers_;                    // abonne View + LEDs (copie d'un petit tableau de Delegates)
  scene_ = Scene::Playing;
  wakeTicks_ = fireTicks_ = 0;
  view_.showGame(*g);
  g->onChange().emit(*g);                        // game.notifyObservers() après la création, comme en Java
}

void Controller::enterMenu() {
  host_.destroy();
  scene_ = Scene::Menu;
  wakeTicks_ = fireTicks_ = 0;
  view_.showMenu(selected_, circuit_);
  if (menuHook_) menuHook_();
}

void Controller::tick(const InputFrame& in, uint32_t entropy) {
  if (scene_ == Scene::Menu) menuTick(in, entropy);
  else playTick(in, entropy);
}

void Controller::menuTick(const InputFrame& in, uint32_t entropy) {
  if (in.pressed & kUp) {
    selected_ = static_cast<uint8_t>((selected_ + kGameCount - 1) % kGameCount);
    view_.showMenu(selected_, circuit_);
  }
  if (in.pressed & kDown) {
    selected_ = static_cast<uint8_t>((selected_ + 1) % kGameCount);
    view_.showMenu(selected_, circuit_);
  }
  if (selected_ == static_cast<uint8_t>(GameType::Race)) {
    if (in.pressed & kLeft) {
      circuit_ = static_cast<uint8_t>((circuit_ + 2) % 3);
      view_.showMenu(selected_, circuit_);
    }
    if (in.pressed & kRight) {
      circuit_ = static_cast<uint8_t>((circuit_ + 1) % 3);
      view_.showMenu(selected_, circuit_);
    }
  }
  if (in.pressed & (kSel | kWake)) startGame(static_cast<GameType>(selected_), entropy);
}

void Controller::playTick(const InputFrame& in, uint32_t entropy) {
  Game& g = *host_.get();

  // Appui long sur WAKE (~1 s) : retour au menu depuis n'importe quel état
  if (in.held & kWake) {
    if (wakeTicks_ < 255) ++wakeTicks_;
    if (wakeTicks_ == cfg::kLongPressTicks) {
      enterMenu();
      return;
    }
  } else {
    wakeTicks_ = 0;
  }

  if (in.pressed & kWake) {
    if (g.isAlive()) {
      g.togglePlayPause();                       // Java : bouton Play <-> Pause
    } else {
      enterMenu();
      return;
    }
  }

  if (!g.isAlive()) {                            // Perdu / gagné : SEL relance le même jeu
    if (in.pressed & kSel) startGame(g.type(), entropy);
    return;
  }

  if (g.isPause()) {
    if (in.pressed & kDown) g.stopGame();        // Java : bouton "Arret"
    return;
  }

  // (held | pressed) : un appui plus court qu'un tick bouge quand même d'un pas
  const uint8_t act = static_cast<uint8_t>(in.held | in.pressed);
  if (act & kLeft) g.moveLeft();
  if (act & kRight) g.moveRight();

  if (in.pressed & kSel) {
    g.shoot();
    fireTicks_ = 0;
  } else if (in.held & kSel) {                   // auto-répétition, comme la répétition de touche d'un OS
    if (++fireTicks_ >= cfg::kFireRepeatTicks) {
      g.shoot();
      fireTicks_ = 0;
    }
  } else {
    fireTicks_ = 0;
  }

  g.setInput(in.held);
  g.gameLoop();
}

}  // namespace arcade