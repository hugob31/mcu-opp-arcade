#include "arcade/Race.hpp"
#include <cmath>

namespace arcade {
namespace {

constexpr float kPi = 3.14159265f;
constexpr float kScaleX = static_cast<float>(cfg::kFieldW) / 800.0f;  // 0.70
constexpr float kScaleY = static_cast<float>(cfg::kFieldH) / 520.0f;  // ~0.73

struct Pt { float x, y; };
struct ObsDef { float t, lat; };

// Circuits repris de Circuit.java (coordonnées logiques 800x520, remises à l'échelle dans load())
constexpr Pt kCtrl0[] = {{140,110},{400,80},{660,110},{730,260},{660,410},{400,440},{140,410},{70,260}};
constexpr Pt kCtrl1[] = {{110,100},{300,75},{470,140},{630,80},{730,190},{705,300},{730,430},{560,465},{420,385},{270,465},{115,430},{65,270}};
constexpr Pt kCtrl2[] = {{100,90},{270,65},{390,150},{510,70},{700,85},{740,210},{630,280},{720,420},{520,465},{410,375},{300,465},{120,455},{70,350},{190,290},{110,200}};

constexpr ObsDef kObs0[] = {{0.10f,-10.f},{0.22f,10.f},{0.38f,-10.f},{0.52f,10.f},{0.66f,-10.f},{0.80f,10.f}};
constexpr ObsDef kObs1[] = {{0.08f,10.f},{0.18f,-10.f},{0.30f,10.f},{0.42f,-10.f},{0.55f,10.f},{0.68f,-10.f},{0.80f,10.f},{0.88f,-10.f}};
constexpr ObsDef kObs2[] = {{0.07f,-10.f},{0.17f,10.f},{0.27f,-10.f},{0.37f,10.f},{0.47f,-10.f},{0.57f,10.f},{0.67f,-10.f},{0.77f,10.f},{0.86f,-10.f}};

constexpr float clampf(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

float normalizeAngle(float a) {
  while (a > kPi) a -= 2.0f * kPi;
  while (a < -kPi) a += 2.0f * kPi;
  return a;
}

}  // namespace

// ========================================================================= Circuit
void Circuit::load(uint8_t index) {
  const Pt* ctrl = kCtrl0;
  uint8_t m = 8;
  uint16_t startIdx = 18;
  const ObsDef* obsDef = kObs0;
  obsCount_ = 6;

  if (index == 1) {
    ctrl = kCtrl1; m = 12; startIdx = 8; obsDef = kObs1; obsCount_ = 8;
  } else if (index >= 2) {
    ctrl = kCtrl2; m = 15; startIdx = 42; obsDef = kObs2; obsCount_ = 9;
  }

  constexpr uint8_t kSteps = 12;
  float sx[kMaxPts];
  float sy[kMaxPts];
  const uint16_t total = static_cast<uint16_t>(m * kSteps);

  for (uint8_t i = 0; i < m; ++i) {
    const Pt& p0 = ctrl[(i + m - 1) % m];
    const Pt& p1 = ctrl[i];
    const Pt& p2 = ctrl[(i + 1) % m];
    const Pt& p3 = ctrl[(i + 2) % m];
    for (uint8_t s = 0; s < kSteps; ++s) {
      const float t = static_cast<float>(s) / static_cast<float>(kSteps);
      const float t2 = t * t, t3 = t2 * t;
      const float rx = 0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * t +
                               (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
                               (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
      const float ry = 0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * t +
                               (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 +
                               (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
      sx[i * kSteps + s] = rx * kScaleX;
      sy[i * kSteps + s] = ry * kScaleY;
    }
  }

  n_ = total;
  for (uint16_t i = 0; i < n_; ++i) {
    const uint16_t k = static_cast<uint16_t>((i + startIdx) % n_);
    xs_[i] = sx[k];
    ys_[i] = sy[k];
  }

  float len = 0.0f;
  for (uint16_t i = 0; i < n_; ++i) {
    const uint16_t nxt = static_cast<uint16_t>((i + 1) % n_);
    len += std::hypotf(xs_[nxt] - xs_[i], ys_[nxt] - ys_[i]);
  }
  avgSpacing_ = len / static_cast<float>(n_);

  for (uint8_t i = 0; i < obsCount_; ++i) {
    const int idx = static_cast<int>(obsDef[i].t * static_cast<float>(n_)) % n_;
    obs_[i].x = xs_[idx] + normalX(idx) * obsDef[i].lat;
    obs_[i].y = ys_[idx] + normalY(idx) * obsDef[i].lat;
  }
}

float Circuit::heading(int i) const {
  return std::atan2(y(i + 1) - y(i - 1), x(i + 1) - x(i - 1));
}
float Circuit::normalX(int i) const { return -std::sin(heading(i)); }
float Circuit::normalY(int i) const { return std::cos(heading(i)); }

float Circuit::distanceToRoad(float px, float py) const {
  float best2 = 1e9f;
  for (uint16_t i = 0; i < n_; ++i) {
    const float dx = xs_[i] - px;
    const float dy = ys_[i] - py;
    const float d2 = dx * dx + dy * dy;
    if (d2 < best2) best2 = d2;
  }
  return std::sqrt(best2);
}

// ========================================================================= Race
Race::Race(uint32_t seed, uint8_t circuitIndex) : Game(GameType::Race, seed) {
  circuit_.load(circuitIndex);
  uint8_t ai = 0;
  for (uint8_t k = 0; k < kNbCars; ++k) {
    Car& c = cars_[k];
    if (k == kNbCars - 1) {
      c.player = true;
      c.colorIdx = 0;
      c.skill = 1.0f;
      c.lane = 0.0f;
    } else {
      ++ai;
      c.player = false;
      c.colorIdx = ai;
      c.skill = 0.78f + 0.025f * static_cast<float>(ai);
      c.lane = (static_cast<float>(rng_.below(100)) / 100.0f - 0.5f) * 24.0f;
    }
    placeOnGrid(c, k);
  }
}

void Race::placeOnGrid(Car& c, uint8_t slot) {
  const int row = slot / 2;
  const float side = (slot % 2 == 0) ? -1.0f : 1.0f;
  const int back = static_cast<int>((18.0f + static_cast<float>(row) * 26.0f) / circuit_.avgSpacing());
  const int idx = static_cast<int>(circuit_.size()) - back;
  c.place(circuit_.x(idx) + circuit_.normalX(idx) * side * 10.0f,
          circuit_.y(idx) + circuit_.normalY(idx) * side * 10.0f,
          circuit_.heading(idx));
  c.wp = 0;
  advanceProgress(c);
}

void Race::step() {
  updateNitro();

  const bool up = (inputHeld_ & kUp) != 0;
  const bool down = (inputHeld_ & kDown) != 0;
  const bool left = (inputHeld_ & kLeft) != 0;
  const bool right = (inputHeld_ & kRight) != 0;

  const float throttle = nitroActive_ ? 1.0f : (up ? 1.0f : (down ? -1.0f : 0.0f));
  const float steer = (right ? 1.0f : 0.0f) - (left ? 1.0f : 0.0f);
  drive(cars_[kNbCars - 1], throttle, steer, nitroActive_);

  for (uint8_t i = 0; i < kNbCars - 1; ++i) aiDrive(cars_[i]);

  collisions();

  for (uint8_t i = 0; i < kNbCars; ++i) {
    if (!cars_[i].finished) advanceProgress(cars_[i]);
    if (state() != GameState::Play) return;
  }
  notify();
}

void Race::updateNitro() {
  const bool sel = (inputHeld_ & kSel) != 0;
  if (sel && nitro_ > 0.0f && !nitroLocked_) {
    nitroActive_ = true;
    nitro_ -= 1.0f;
    if (nitro_ <= 0.0f) {
      nitro_ = 0.0f;
      nitroLocked_ = true;
      nitroActive_ = false;
    }
  } else {
    nitroActive_ = false;
    nitro_ = clampf(nitro_ + 0.3f, 0.0f, kNitroMax);
    if (nitroLocked_ && nitro_ >= 25.0f) nitroLocked_ = false;
  }
}

void Race::drive(Car& c, float throttle, float steer, bool boost) {
  const bool offRoad = circuit_.distanceToRoad(c.px, c.py) > (Circuit::kRoadW * 0.5f);
  const float baseMax = 3.2f;  // adapté à l'échelle 560x380
  const float top = baseMax * c.skill * (boost ? 1.55f : 1.0f) * (offRoad ? 0.45f : 1.0f);

  if (throttle > 0.0f)      c.speed += (boost ? 0.25f : 0.11f) * throttle;
  else if (throttle < 0.0f) c.speed += 0.18f * throttle;
  else                      c.speed *= 0.985f;
  if (offRoad) c.speed *= 0.97f;

  if (c.speed > top) c.speed = (c.speed - 0.12f > top) ? (c.speed - 0.12f) : top;
  if (c.speed < -top * 0.4f) c.speed = -top * 0.4f;

  const float grip = clampf(std::fabs(c.speed) / 1.5f, 0.0f, 1.0f);
  c.angle += 0.075f * steer * grip * (c.speed >= 0.0f ? 1.0f : -1.0f);

  c.px = clampf(c.px + std::cos(c.angle) * c.speed, 8.0f, static_cast<float>(cfg::kFieldW) - 8.0f);
  c.py = clampf(c.py + std::sin(c.angle) * c.speed, 8.0f, static_cast<float>(cfg::kFieldH) - 8.0f);
}

void Race::aiDrive(Car& c) {
  const int t = static_cast<int>(c.wp) + 4;
  const float tx = circuit_.x(t) + circuit_.normalX(t) * c.lane;
  const float ty = circuit_.y(t) + circuit_.normalY(t) * c.lane;
  float diff = normalizeAngle(std::atan2(ty - c.py, tx - c.px) - c.angle);

  const float cs = std::cos(c.angle), sn = std::sin(c.angle);
  for (uint8_t i = 0; i < circuit_.obstacleCount(); ++i) {
    const RaceObstacle& o = circuit_.obstacle(i);
    const float dx = o.x - c.px, dy = o.y - c.py;
    const float d = std::hypotf(dx, dy);
    const float ahead = dx * cs + dy * sn;
    const float lateral = -dx * sn + dy * cs;
    if (d < 42.0f && ahead > 0.0f && std::fabs(lateral) < 18.0f) {
      diff += (lateral >= 0.0f ? -1.0f : 1.0f) * 0.9f * (1.0f - d / 42.0f);
    }
  }

  const float steer = clampf(diff * 2.0f, -1.0f, 1.0f);
  const float throttle = (std::fabs(diff) < 0.45f) ? 1.0f : (c.speed > 1.8f ? 0.0f : 0.6f);
  drive(c, throttle, steer, false);

  c.stuckTicks = (std::fabs(c.speed) < 0.3f) ? static_cast<uint8_t>(c.stuckTicks + 1) : 0;
  if (c.stuckTicks > 45) {
    const int back = static_cast<int>(c.wp) - 2;
    c.place(circuit_.x(back), circuit_.y(back), circuit_.heading(back));
    c.stuckTicks = 0;
  }
}

void Race::collisions() {
  for (uint8_t i = 0; i < kNbCars; ++i) {
    Car& c = cars_[i];
    for (uint8_t j = 0; j < circuit_.obstacleCount(); ++j) {
      const RaceObstacle& o = circuit_.obstacle(j);
      const float dx = c.px - o.x, dy = c.py - o.y;
      const float d = std::hypotf(dx, dy);
      constexpr float kMin = Car::kRadius + 9.0f;
      if (d < kMin && d > 0.001f) {
        c.px += dx / d * (kMin - d);
        c.py += dy / d * (kMin - d);
        c.speed *= 0.4f;
      }
    }
  }
  for (uint8_t i = 0; i < kNbCars; ++i) {
    for (uint8_t j = static_cast<uint8_t>(i + 1); j < kNbCars; ++j) {
      Car& a = cars_[i];
      Car& b = cars_[j];
      const float dx = b.px - a.px, dy = b.py - a.py;
      const float d = std::hypotf(dx, dy);
      constexpr float kMin = Car::kRadius * 2.0f;
      if (d < kMin && d > 0.001f) {
        const float push = (kMin - d) * 0.5f;
        a.px -= dx / d * push; a.py -= dy / d * push;
        b.px += dx / d * push; b.py += dy / d * push;
        a.speed *= 0.97f; b.speed *= 0.97f;
      }
    }
  }
}

void Race::advanceProgress(Car& c) {
  uint16_t guard = circuit_.size();
  while (!c.finished && guard-- > 0 &&
         std::hypotf(circuit_.x(c.wp) - c.px, circuit_.y(c.wp) - c.py) < 30.0f) {
    ++c.wp;
    if (c.wp >= circuit_.size()) {
      c.wp = 0;
      ++c.lap;
      if (c.lap >= kLaps) finish(c);
    }
  }
}

void Race::finish(Car& c) {
  c.finished = true;
  c.finishOrder = static_cast<int8_t>(finishedCount_++);
  if (c.player) {
    const int rank = c.finishOrder + 1;
    score_ = (kNbCars + 1 - rank) * 100;
    if (rank <= 3) win("PODIUM !");
    else lose("TERMINE");
  }
}

uint8_t Race::rankOf(const Car& c) const {
  uint8_t rank = 1;
  for (uint8_t i = 0; i < kNbCars; ++i) {
    const Car& o = cars_[i];
    if (&o == &c) continue;
    if (o.finished && c.finished) {
      if (o.finishOrder < c.finishOrder) ++rank;
    } else if (o.finished) {
      ++rank;
    } else if (!c.finished) {
      const int po = o.lap * circuit_.size() + o.wp;
      const int pc = c.lap * circuit_.size() + c.wp;
      if (po > pc) ++rank;
      else if (po == pc && distToNext(o) < distToNext(c)) ++rank;
    }
  }
  return rank;
}

float Race::distToNext(const Car& c) const {
  return std::hypotf(circuit_.x(c.wp) - c.px, circuit_.y(c.wp) - c.py);
}

}  // namespace arcade