#include "arcade/View.hpp"
#include "arcade/Config.hpp"
#include "arcade/Pong.hpp"
#include "arcade/Race.hpp"
#include "arcade/SpaceInvaders.hpp"
#include "assets/Sprites.hpp"
#include "gfx/Gfx.hpp"

namespace arcade {

namespace {

constexpr const char* kMenuNames[kGameCount] = {"PONG", "SPACE INVADERS", "RACE 2D"};

constexpr const char* kCircuitNames[3] = {
    "< Circuit 1 - Ovale >", "< Circuit 2 - Haricot >", "< Circuit 3 - Serpentin >"};

constexpr gfx::Color kCarColors[Race::kNbCars] = {
    gfx::rgb(255, 205, 0),   gfx::rgb(230, 60, 60),  gfx::rgb(70, 140, 255),
    gfx::rgb(255, 130, 30),  gfx::rgb(190, 90, 220), gfx::rgb(60, 200, 200),
    gfx::rgb(240, 120, 170), gfx::rgb(240, 240, 240)};

using cfg::kFieldH;
using cfg::kFieldW;
using cfg::kFieldX;
using cfg::kFieldY;

const gfx::Sprite& alienSprite(uint8_t row) {
  return row == 0 ? assets::kAlienRow0 : (row == 1 ? assets::kAlienRow1 : assets::kAlienRow2);
}

char* putStr(char* p, const char* s) {
  while (*s) *p++ = *s++;
  return p;
}

char* putInt(char* p, int v) {
  if (v < 0) {
    *p++ = '-';
    v = -v;
  }
  char tmp[11];
  int n = 0;
  do {
    tmp[n++] = static_cast<char>('0' + v % 10);
    v /= 10;
  } while (v != 0);
  while (n) *p++ = tmp[--n];
  return p;
}

int centeredX(const char* s, uint8_t scale, int areaX, int areaW) {
  return areaX + (areaW - gfx::textWidth(s, scale)) / 2;
}

void blitInField(const Entity& e) {
  if (e.alive && e.sprite != nullptr) gfx::blit(*e.sprite, kFieldX + e.x, kFieldY + e.y);
}

}  // namespace

void View::showMenu(uint8_t selected, uint8_t circuit) {
  scene_ = Scene::Menu;
  selected_ = selected;
  circuit_ = circuit < 3 ? circuit : 0;
  game_ = nullptr;
  dirty_ = true;
}

void View::showGame(const Game& g) {
  scene_ = Scene::Game;
  game_ = &g;
  chromeFrames_ = 2;
  dirty_ = true;
}

void View::render() {
  dirty_ = false;
  if (scene_ == Scene::Menu || game_ == nullptr) renderMenu();
  else renderGame();
}

// ------------------------------------------------------------------ menu
void View::renderMenu() {
  gfx::resetClip();
  gfx::fillRect(0, 0, gfx::kScreenW, gfx::kScreenH, color::kDark);

  const char* title = "SELECT GAME";
  gfx::text(centeredX(title, 4, 0, gfx::kScreenW), 40, title, 4, color::kWhite);
  const char* sub = "STM32H747I-DISCO  -  C++ embarque";
  gfx::text(centeredX(sub, 2, 0, gfx::kScreenW), 85, sub, 2, color::kHelp);

  for (uint8_t i = 0; i < kGameCount; ++i) {
    const int y = 140 + i * 68;
    const bool sel = (i == selected_);
    if (sel) gfx::fillRect(180, y - 12, 440, 52, color::kAccent);
    gfx::text(centeredX(kMenuNames[i], 3, 0, gfx::kScreenW), y, kMenuNames[i], 3,
              sel ? color::kWhite : color::kHelp);
  }

  if (selected_ == static_cast<uint8_t>(GameType::Race)) {
    const char* cname = kCircuitNames[circuit_];
    gfx::text(centeredX(cname, 2, 0, gfx::kScreenW), 350, cname, 2, color::kStatus);
  }

  const char* hint = (selected_ == static_cast<uint8_t>(GameType::Race))
                         ? "GAUCHE/DROITE : circuit   |   SEL : jouer"
                         : "Joystick HAUT/BAS : choisir   |   SEL : jouer";
  gfx::text(centeredX(hint, 2, 0, gfx::kScreenW), 420, hint, 2, color::kHelp);
}

// ------------------------------------------------------------------ jeu
void View::drawChrome(const Game& g) {
  gfx::resetClip();
  gfx::fillRect(0, 0, gfx::kScreenW, gfx::kScreenH, color::kDark);
  gfx::text(kFieldX, 8, g.title(), 3, color::kWhite);
  gfx::text(kFieldX, 36, g.help(), 1, color::kHelp);
  gfx::rect(kFieldX - 1, kFieldY - 1, kFieldW + 2, kFieldH + 2, color::kBorder);
}

void View::renderGame() {
  const Game& g = *game_;

  if (chromeFrames_ > 0) {
    drawChrome(g);
    --chromeFrames_;
  }

  const gfx::Color bg = (g.type() == GameType::Race) ? gfx::rgb(60, 150, 60) : color::kField;
  gfx::fillRect(kFieldX, kFieldY, kFieldW, kFieldH, bg);
  gfx::setClip(kFieldX, kFieldY, kFieldW, kFieldH);
  if (g.type() == GameType::Pong) drawPong(static_cast<const Pong&>(g));
  else if (g.type() == GameType::SpaceInvaders) drawInvaders(static_cast<const SpaceInvaders&>(g));
  else drawRace(static_cast<const Race&>(g));
  gfx::resetClip();

  drawStatus(g);
  drawOverlay(g);
}

void View::drawPong(const Pong& p) {
  blitInField(p.ball());
  blitInField(p.paddle());
}

void View::drawInvaders(const SpaceInvaders& si) {
  blitInField(si.player());
  si.enemies().forEachAlive([](uint8_t i, int x, int y) {
    gfx::blit(alienSprite(Enemies::rowOf(i)), kFieldX + x, kFieldY + y);
  });
  si.bullets().forEach([](const Bullet& b) { blitInField(b); });
}

void View::drawRace(const Race& r) {
  const Circuit& c = r.circuit();
  const int road = static_cast<int>(Circuit::kRoadW);
  const int half = road / 2;

  // Bordures rouge/blanc + asphalte (dessinés par pavés DMA2D le long de la spline)
  for (uint16_t i = 0; i < c.size(); ++i) {
    const int cx = kFieldX + static_cast<int>(c.x(i));
    const int cy = kFieldY + static_cast<int>(c.y(i));
    const gfx::Color kerb = ((i / 2) & 1) ? color::kWhite : gfx::rgb(200, 40, 40);
    gfx::fillRect(cx - half - 4, cy - half - 4, road + 8, road + 8, kerb);
  }
  const gfx::Color asphalt = gfx::rgb(140, 140, 150);
  for (uint16_t i = 0; i < c.size(); ++i) {
    const int cx = kFieldX + static_cast<int>(c.x(i));
    const int cy = kFieldY + static_cast<int>(c.y(i));
    gfx::fillRect(cx - half, cy - half, road, road, asphalt);
  }

  // Ligne de départ (point 0)
  const int sx = kFieldX + static_cast<int>(c.x(0));
  const int sy = kFieldY + static_cast<int>(c.y(0));
  gfx::fillRect(sx - 3, sy - half, 6, road, color::kWhite);

  // Obstacles (sprite ball.png déjà en flash)
  for (uint8_t i = 0; i < c.obstacleCount(); ++i) {
    const RaceObstacle& o = c.obstacle(i);
    gfx::blit(assets::kBall, kFieldX + static_cast<int>(o.x) - 7,
              kFieldY + static_cast<int>(o.y) - 7);
  }

  // Voitures (IA puis joueur avec contour blanc)
  const Car* cars = r.cars();
  for (uint8_t i = 0; i < Race::kNbCars; ++i) {
    const Car& car = cars[i];
    const int cx = kFieldX + static_cast<int>(car.px);
    const int cy = kFieldY + static_cast<int>(car.py);
    if (car.player) gfx::rect(cx - 10, cy - 10, 20, 20, color::kWhite);
    gfx::fillRect(cx - 7, cy - 7, 14, 14, kCarColors[car.colorIdx]);
    gfx::rect(cx - 7, cy - 7, 14, 14, color::kBlack);
  }

  // Jauge de nitro (en bas à gauche du terrain)
  const int bx = kFieldX + 10, by = kFieldY + kFieldH - 20, bw = 120, bh = 10;
  gfx::fillRect(bx - 2, by - 12, bw + 4, bh + 14, color::kDark);
  gfx::text(bx, by - 10, "NITRO", 1, color::kWhite);
  gfx::fillRect(bx, by, bw, bh, gfx::rgb(60, 60, 60));
  const int fillW = static_cast<int>(bw * r.nitro() / Race::kNitroMax);
  const gfx::Color nc = r.isNitroActive() ? gfx::rgb(255, 140, 0) : gfx::rgb(0, 180, 255);
  if (fillW > 0) gfx::fillRect(bx, by, fillW, bh, nc);
  gfx::rect(bx, by, bw, bh, color::kWhite);
}

void View::drawStatus(const Game& g) {
  const int barY = kFieldY + kFieldH;
  const int barH = gfx::kScreenH - barY;
  gfx::fillRect(kFieldX - 1, barY, kFieldW + 2, barH, color::kDark);

  char buf[48];
  char* p = buf;
  if (g.type() == GameType::Race) {
    const Race& r = static_cast<const Race&>(g);
    p = putStr(p, "Tour ");
    p = putInt(p, r.playerLap());
    p = putStr(p, "/3 | Pos ");
    p = putInt(p, r.playerRank());
    p = putStr(p, "/8 | Nitro ");
    p = putInt(p, static_cast<int>(r.nitro()));
    p = putStr(p, "%");
  } else {
    p = putStr(p, "Score: ");
    p = putInt(p, g.score());
    p = putStr(p, " | Vies: ");
    p = putInt(p, g.lives());
  }
  *p = '\0';
  gfx::text(kFieldX, barY + 17, buf, 2, color::kStatus);

  const char* hint = nullptr;
  if (!g.isAlive()) hint = "SEL : rejouer | WAKE : menu";
  else if (g.isPause()) hint = "WAKE : reprendre | BAS : arret";
  if (hint != nullptr) gfx::text(kFieldX + kFieldW - gfx::textWidth(hint, 1), barY + 36, hint, 1, color::kHelp);

#if defined(ARCADE_PROFILE) && ARCADE_PROFILE
  gfx::fillRect(kFieldX + kFieldW + 1, barY, gfx::kScreenW - (kFieldX + kFieldW + 1), barH, color::kDark);
  char prof[24];
  char* q = putStr(prof, "tick ");
  q = putInt(q, static_cast<int>(tickUs_));
  q = putStr(q, "us");
  *q = '\0';
  gfx::text(kFieldX + kFieldW + 8, barY + 10, prof, 1, color::kHelp);
  q = putStr(prof, "draw ");
  q = putInt(q, static_cast<int>(frameUs_));
  q = putStr(q, "us");
  *q = '\0';
  gfx::text(kFieldX + kFieldW + 8, barY + 24, prof, 1, color::kHelp);
#else
  (void)tickUs_;
  (void)frameUs_;
#endif
}

void View::drawOverlay(const Game& g) {
  const char* msg = nullptr;
  uint8_t scale = 5;
  bool outlined = true;
  gfx::Color c = color::kBlack;

  if (!g.isAlive()) msg = g.message();
  else if (g.isPause()) msg = "PAUSE";
  else if (g.message()[0] != '\0') {
    msg = g.message();
    scale = 10;
    outlined = false;
    c = color::kRed;
  }
  if (msg == nullptr) return;

  const int x = centeredX(msg, scale, kFieldX, kFieldW);
  const int y = kFieldY + (kFieldH - 8 * scale) / 2;
  gfx::setClip(kFieldX, kFieldY, kFieldW, kFieldH);
  if (outlined) gfx::textOutlined(x, y, msg, scale, c, color::kWhite);
  else gfx::text(x, y, msg, scale, c);
  gfx::resetClip();
}

}  // namespace arcade