// Tests natifs (PC) de la logique de jeu + captures d'écran du rendu logiciel.
//   make -C host_test run
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "arcade/Controller.hpp"
#include "arcade/GameHost.hpp"
#include "arcade/IntMath.hpp"
#include "arcade/StatusLeds.hpp"
#include "arcade/View.hpp"

namespace gfx { void hostDumpPPM(const char*); void hostClear(Color); }
namespace platform { uint32_t ledMask(); }

using namespace arcade;

static int gFail = 0, gChecks = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    ++gChecks;                                                                   \
    if (!(cond)) { ++gFail; std::printf("  ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
  } while (0)

// ------------------------------------------------------------------------------------------
// 1. Briques génériques
// ------------------------------------------------------------------------------------------
struct Counter { int n = 0; void inc(const Game&) { ++n; } };
static int gFree = 0;
static void freeFn(const Game&) { ++gFree; }

static void testDelegateSignal() {
  std::puts("[1] Delegate / Signal / Pool / Rng");
  Counter a, b;
  Signal<void(const Game&), 2> sig;
  using D = Delegate<void(const Game&)>;
  CHECK(sig.connect(D::bind<&Counter::inc>(&a)));
  CHECK(!sig.connect(D::bind<&Counter::inc>(&a)));       // doublon refusé
  CHECK(sig.connect(D::bind<&Counter::inc>(&b)));
  CHECK(!sig.connect(D::bind<&freeFn>()));               // table pleine (N = 2)
  Pong dummy(1);
  sig.emit(dummy);
  CHECK(a.n == 1 && b.n == 1);
  CHECK(sig.disconnect(D::bind<&Counter::inc>(&a)));
  sig.emit(dummy);
  CHECK(a.n == 1 && b.n == 2);
  CHECK(sizeof(D) == 2 * sizeof(void*));

  Pool<Bullet, 4> pool;
  Bullet* p[5];
  for (int i = 0; i < 4; ++i) { p[i] = pool.acquire(); CHECK(p[i] != nullptr); }
  CHECK(pool.acquire() == nullptr);                      // plein -> nullptr, pas de crash
  CHECK(pool.size() == 4);
  pool.release(p[1]);
  CHECK(pool.size() == 3);
  Bullet* again = pool.acquire();
  CHECK(again == p[1]);                                  // réutilisation du trou libéré
  int seen = 0;
  pool.forEach([&](Bullet&) { ++seen; });
  CHECK(seen == 4);
  pool.forEach([&](Bullet& b2) { pool.release(&b2); });  // release pendant le parcours
  CHECK(pool.size() == 0);

  Rng r(12345);
  int hits = 0;
  for (int i = 0; i < 1000000; ++i) hits += r.chance16(1966);
  std::printf("    chance16(1966) sur 1e6 tirages : %.4f (Java : 0.03)\n", hits / 1e6);
  CHECK(std::fabs(hits / 1e6 - 0.03) < 0.002);
  for (int i = 0; i < 100000; ++i) CHECK(r.below(18) < 18);
}

// ------------------------------------------------------------------------------------------
// 2. Arrondi du rebond Pong : roundDiv() == Math.round(double)
// ------------------------------------------------------------------------------------------
static void testRoundParity() {
  std::puts("[2] Pong : rebond sur la raquette = formule Java (arrondi entier)");
  int bad = 0;
  // ball.w = 15, paddle.w = 80 ; d = 2*ball.cx - 2*paddle.cx varie sur toute la plage de collision
  for (int d = -110; d <= 110; ++d) {
    const double rel = (d / 2.0) / (80 / 2.0);                // (ball.cx - paddle.cx) / (w / 2.0)
    const int javaVx = (int)std::floor(rel * 5 + 0.5);        // Math.round
    if (javaVx != roundDiv(5 * d, 80)) ++bad;
  }
  CHECK(bad == 0);
}

// ------------------------------------------------------------------------------------------
// 3. Enemies : formation (offset + masque) == transcription littérale de Enemies.java
// ------------------------------------------------------------------------------------------
struct RefAlien { int x, y, w = 30, h = 20; bool alive = true; };
struct RefEnemies {
  std::vector<RefAlien> l; int dir = 1; int fw;
  explicit RefEnemies(int fieldW) : fw(fieldW) {
    for (int i = 0; i < 6; ++i) for (int j = 0; j < 3; ++j) l.push_back({50 + i * 50, 30 + j * 40});
  }
  int countAlive() const { int n = 0; for (auto& e : l) n += e.alive; return n; }
  void move() {
    int alive = countAlive(); if (!alive) return;
    int minX = INT_MAX, maxR = INT_MIN;
    for (auto& e : l) if (e.alive) { minX = std::min(minX, e.x); maxR = std::max(maxR, e.x + e.w); }
    int speed = 2 + ((int)l.size() - alive) / 5, step = speed * dir;
    bool hit = (dir > 0 && maxR + step > fw - 10) || (dir < 0 && minX + step < 10);
    if (hit) { dir = -dir; for (auto& e : l) e.y += 12; } else for (auto& e : l) e.x += step;
  }
};

static void testEnemiesParity() {
  std::puts("[3] Enemies : parité avec la version Java (transcription littérale)");
  Rng rng(777);
  long compared = 0;
  for (int game = 0; game < 300; ++game) {
    Enemies fast; fast.reset(560);
    RefEnemies ref(560);
    for (int t = 0; t < 4000 && fast.any(); ++t) {
      if (rng.chance16(900)) {                              // tue un alien au hasard (même index des 2 côtés)
        uint8_t n = (uint8_t)rng.below(fast.countAlive());
        uint8_t idx = fast.nthAlive(n);                     // index ligne-major : row*6 + col
        fast.kill(idx);
        ref.l[(idx % 6) * 3 + idx / 6].alive = false;       // index Java : col*3 + row
      }
      fast.move(); ref.move();
      CHECK(fast.countAlive() == ref.countAlive());
      int refLowest = -1000;
      for (uint8_t i = 0; i < 18; ++i) {
        const RefAlien& r = ref.l[(i % 6) * 3 + i / 6];
        CHECK(fast.isAlive(i) == r.alive);
        if (r.alive) {
          CHECK(fast.x(i) == r.x && fast.y(i) == r.y);
          refLowest = std::max(refLowest, r.y + r.h);
          ++compared;
        }
      }
      CHECK(fast.lowestBottom() == refLowest);
    }
  }
  std::printf("    %ld positions d'aliens comparées\n", compared);
}

// ------------------------------------------------------------------------------------------
// 4. Parties complètes : robot joueur, invariants, taille max du pool
// ------------------------------------------------------------------------------------------
static InputFrame frame(uint8_t held, uint8_t pressed = 0) { InputFrame f; f.held = held; f.pressed = pressed; return f; }

struct Rig {
  GameHost host; View view; Controller ctl{host, view}; StatusLeds leds;
  Rig() {
    ctl.addGameObserver(Game::ChangeSignal::Slot::bind<&View::onGameChanged>(&view));
    ctl.addGameObserver(Game::ChangeSignal::Slot::bind<&StatusLeds::onGameChanged>(&leds));
    ctl.setMenuHook(Delegate<void()>::bind<&StatusLeds::onMenu>(&leds));
    ctl.begin();
  }
};

static void shot(Rig& r, const char* path) { gfx::hostClear(0); r.view.render(); gfx::hostDumpPPM(path); }

static void testMenuAndPong(bool dump) {
  std::puts("[4a] Menu -> Pong (robot qui suit la balle)");
  Rig r;
  CHECK(r.ctl.inMenu());
  if (dump) shot(r, "shot_menu.ppm");
  r.ctl.tick(frame(0, kSel), 42);                 // lance Pong (sélection 0)
  CHECK(!r.ctl.inMenu());
  Pong* g = static_cast<Pong*>(r.ctl.game());
  CHECK(g && g->type() == GameType::Pong);
  CHECK(g->countdown() == 3 && !g->isPlaying());
  CHECK(r.view.needsRedraw());
  int ticks = 0, bounces = 0, lastScore = 0;
  bool dumpedCountdown = false, dumpedPlay = false;
  while (g->isAlive() && ticks < 20000) {
    if (dump && !dumpedCountdown && ticks == 5) { shot(r, "shot_pong_countdown.ppm"); dumpedCountdown = true; }
    uint8_t held = 0;
    if (g->isPlaying()) {
      const int target = g->ball().centerX2(), mine = g->paddle().centerX2();
      if (target > mine + 10) held = kRight; else if (target < mine - 10) held = kLeft;
    }
    r.ctl.tick(frame(held), 1);
    ++ticks;
    CHECK(g->ball().x >= 0 && g->ball().x <= cfg::kFieldW - g->ball().w);
    CHECK(g->ball().y >= 0 && g->ball().y <= 360);
    CHECK(g->paddle().x >= 0 && g->paddle().x + g->paddle().w <= cfg::kFieldW);
    if (g->score() != lastScore) { ++bounces; lastScore = g->score(); }
    if (dump && !dumpedPlay && g->isPlaying() && g->score() == 2) { shot(r, "shot_pong_play.ppm"); dumpedPlay = true; }
  }
  std::printf("    fin après %d ticks (%.1f s de jeu), score %d, état %d\n", ticks, ticks * 0.030, g->score(), (int)g->state());
  CHECK(g->state() == GameState::Win || g->state() == GameState::Lost);
  CHECK(!g->isAlive());
  if (g->state() == GameState::Win) CHECK(platform::ledMask() & (1u << (int)platform::Led::Blue));
  if (dump) shot(r, "shot_pong_end.ppm");
  // pause : le jeu doit se figer
  r.ctl.tick(frame(0, kSel), 7);                  // rejouer
  Game* g2 = r.ctl.game();
  for (int i = 0; i < 120; ++i) r.ctl.tick(frame(0), 1);   // 3,6 s : décompte terminé
  CHECK(g2->isPlaying());
  r.ctl.tick(frame(kWake, kWake), 1);
  CHECK(g2->isPause());
  const int bx = static_cast<Pong*>(g2)->ball().x;
  for (int i = 0; i < 50; ++i) r.ctl.tick(frame(0), 1);
  CHECK(static_cast<Pong*>(g2)->ball().x == bx);
  if (dump) shot(r, "shot_pong_pause.ppm");
  r.ctl.tick(frame(0, kDown), 1);                 // en pause : BAS = arrêt
  CHECK(g2->state() == GameState::Lost && std::strcmp(g2->message(), "ARRET") == 0);
  // appui long sur WAKE -> menu
  for (int i = 0; i < cfg::kLongPressTicks + 2; ++i) r.ctl.tick(frame(kWake), 1);
  CHECK(r.ctl.inMenu() && r.ctl.game() == nullptr);
}

static void testInvaders(bool dump) {
  std::puts("[4b] Space Invaders (robot : poursuit un alien et tire)");
  int maxBullets = 0, wins = 0, losses = 0, gamesRun = 0;
  for (int seed = 1; seed <= 200; ++seed) {
    Rig r;
    r.ctl.tick(frame(0, kDown), 1);               // menu -> 2e entrée
    r.ctl.tick(frame(0, kSel), (uint32_t)seed * 2654435761u);
    SpaceInvaders* g = static_cast<SpaceInvaders*>(r.ctl.game());
    CHECK(g && g->type() == GameType::SpaceInvaders);
    int ticks = 0; bool dumped = false;
    while (g->isAlive() && ticks < 30000) {
      uint8_t held = 0, pressed = 0;
      if (g->isPlaying()) {
        // vise l'alien vivant le plus bas
        int tx = -1, ty = -1;
        g->enemies().forEachAlive([&](uint8_t, int x, int y) { if (y > ty) { ty = y; tx = x + 15; } });
        const int px = g->player().x + g->player().w / 2;
        if (tx > px + 8) held = kRight; else if (tx < px - 8) held = kLeft;
        if ((ticks & 3) == 0) pressed = kSel;
      }
      r.ctl.tick(frame(held | pressed, pressed), 1);
      ++ticks;
      const int nb = g->bullets().size();
      if (nb > maxBullets) maxBullets = nb;
      CHECK(nb <= SpaceInvaders::kMaxBullets);
      CHECK(g->lives() >= -3 && g->score() >= 0 && g->score() % 10 == 0);
      CHECK(g->player().x >= 0 && g->player().x + g->player().w <= cfg::kFieldW);
      if (dump && seed == 3 && !dumped && g->isPlaying() && g->score() >= 60 && nb >= 2) { shot(r, "shot_invaders_play.ppm"); dumped = true; }
    }
    ++gamesRun;
    CHECK(!g->isAlive());
    (g->state() == GameState::Win ? wins : losses)++;
    if (dump && seed == 3) shot(r, "shot_invaders_end.ppm");
  }
  std::printf("    %d parties : %d gagnées, %d perdues ; bullets simultanées max = %d (pool = %d)\n",
              gamesRun, wins, losses, maxBullets, SpaceInvaders::kMaxBullets);
}

static void testFootprint() {
  std::puts("[5] Empreinte mémoire du modèle (aucune allocation dynamique)");
  std::printf("    sizeof(Entity)=%zu  sizeof(Bullet)=%zu  sizeof(Enemies)=%zu  sizeof(Pong)=%zu\n",
              sizeof(Entity), sizeof(Bullet), sizeof(Enemies), sizeof(Pong));
  std::printf("    sizeof(SpaceInvaders)=%zu  sizeof(GameHost)=%zu  sizeof(View)=%zu  sizeof(Controller)=%zu\n",
              sizeof(SpaceInvaders), sizeof(GameHost), sizeof(View), sizeof(Controller));
}

int main(int argc, char** argv) {
  const bool dump = argc > 1 && std::strcmp(argv[1], "--shots") == 0;
  testDelegateSignal();
  testRoundParity();
  testEnemiesParity();
  testMenuAndPong(dump);
  testInvaders(dump);
  testFootprint();
  std::printf("\n%d vérifications, %d échec(s)\n", gChecks, gFail);
  return gFail ? 1 : 0;
}
