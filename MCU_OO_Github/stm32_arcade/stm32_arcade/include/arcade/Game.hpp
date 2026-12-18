/**
 * Game : classe commune de tous les jeux (Game.java) — le "Modèle" du MVC.
 *
 * Différences clés avec Java :
 *  - Observable.addObserver()/notifyObservers() -> Signal<..., 2> (tableau fixe de callbacks)
 *  - décompte 3-2-1 basé sur le nombre de ticks (pas System.currentTimeMillis()) : déterministe,
 *    figé pendant la pause, testable sans horloge
 *  - String stateMessage -> const char* vers des littéraux en flash (aucune construction de chaîne)
 *  - gameLoop() est un "template method" : la base gère pause/décompte puis appelle step() du jeu
 *
 * Le polymorphisme virtuel est conservé à la granularité "un jeu" (3 appels virtuels / tick),
 * mais il est supprimé au niveau des entités (structures plates, voir Entity.hpp).
 */
#pragma once
#include <cstdint>
#include "arcade/Config.hpp"
#include "arcade/Rng.hpp"
#include "arcade/Signal.hpp"

namespace arcade {

enum class GameState : uint8_t { Play, Pause, Lost, Win };
enum class GameType : uint8_t { Pong, SpaceInvaders, Race };
inline constexpr uint8_t kGameCount = 3;

class Game {
 public:
  using ChangeSignal = Signal<void(const Game&), 2>;

  virtual ~Game() = default;

  // ---------- Lecture (utilisée par la View) ----------
  GameType type() const { return type_; }
  GameState state() const { return state_; }
  bool isAlive() const { return state_ == GameState::Play || state_ == GameState::Pause; }
  bool isPause() const { return state_ == GameState::Pause; }
  bool isPlaying() const { return state_ == GameState::Play && countdown_ == 0; }
  int score() const { return score_; }
  int lives() const { return lives_; }
  const char* message() const { return message_; }
  uint8_t countdown() const { return countdown_; }
  virtual const char* title() const = 0;
  virtual const char* help() const = 0;

  // ---------- Observer ----------
  ChangeSignal& onChange() { return changed_; }

  // ---------- Commandes (par défaut : rien) ----------
  void togglePlayPause();
  void stopGame();
  virtual void moveLeft() {}
  virtual void moveRight() {}
  virtual void shoot() {}
  virtual void setInput(uint8_t) {}

  /** Un pas de simulation (appelé toutes les cfg::kTickMs ms). */
  void gameLoop();

 protected:
  Game(GameType t, uint32_t seed) : rng_(seed), type_(t) { startCountdown(3); }

  virtual void step() = 0;

  void win(const char* msg);
  void lose(const char* msg);
  void startCountdown(uint8_t seconds);
  void notify() { changed_.emit(*this); }

  int score_ = 0;
  int lives_ = 3;
  Rng rng_;

 private:
  bool checkCountdown();

  const GameType type_;
  GameState state_ = GameState::Play;
  const char* message_ = "";
  uint8_t countdown_ = 0;
  uint16_t countdownMs_ = 0;
  ChangeSignal changed_;
};

}  // namespace arcade