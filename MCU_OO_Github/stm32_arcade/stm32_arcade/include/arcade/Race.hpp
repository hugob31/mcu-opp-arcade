#pragma once
#include <cstdint>
#include "arcade/Config.hpp"
#include "arcade/Game.hpp"
#include "arcade/Input.hpp"

namespace arcade {

struct Car {
  static constexpr float kRadius = 6.5f;

  float px = 0.0f;
  float py = 0.0f;
  float angle = 0.0f;
  float speed = 0.0f;
  float skill = 1.0f;
  float lane = 0.0f;
  uint8_t colorIdx = 0;
  bool player = false;
  uint8_t lap = 0;
  uint16_t wp = 0;
  bool finished = false;
  int8_t finishOrder = -1;
  uint8_t stuckTicks = 0;

  void place(float cx, float cy, float a) {
    px = cx;
    py = cy;
    angle = a;
    speed = 0.0f;
  }
};

struct RaceObstacle {
  float x = 0.0f;
  float y = 0.0f;
};

class Circuit {
 public:
  static constexpr float kRoadW = 44.0f;
  static constexpr uint16_t kMaxPts = 180;  // max 15 points de contrôle * 12 pas
  static constexpr uint8_t kMaxObs = 10;

  void load(uint8_t index);

  uint16_t size() const { return n_; }
  float x(int i) const { return xs_[wrap(i)]; }
  float y(int i) const { return ys_[wrap(i)]; }
  float avgSpacing() const { return avgSpacing_; }

  float heading(int i) const;
  float normalX(int i) const;
  float normalY(int i) const;
  float distanceToRoad(float px, float py) const;

  uint8_t obstacleCount() const { return obsCount_; }
  const RaceObstacle& obstacle(uint8_t i) const { return obs_[i]; }

 private:
  uint16_t wrap(int i) const {
    int m = i % static_cast<int>(n_);
    return static_cast<uint16_t>(m < 0 ? m + n_ : m);
  }

  float xs_[kMaxPts]{};
  float ys_[kMaxPts]{};
  uint16_t n_ = 0;
  float avgSpacing_ = 1.0f;
  RaceObstacle obs_[kMaxObs]{};
  uint8_t obsCount_ = 0;
};

class Race final : public Game {
 public:
  static constexpr uint8_t kLaps = 3;
  static constexpr uint8_t kNbCars = 8;
  static constexpr float kNitroMax = 100.0f;

  explicit Race(uint32_t seed, uint8_t circuitIndex = 0);

  const Circuit& circuit() const { return circuit_; }
  const Car* cars() const { return cars_; }
  const Car& player() const { return cars_[kNbCars - 1]; }
  float nitro() const { return nitro_; }
  bool isNitroActive() const { return nitroActive_; }
  uint8_t playerRank() const { return rankOf(cars_[kNbCars - 1]); }
  uint8_t playerLap() const {
    uint8_t l = static_cast<uint8_t>(cars_[kNbCars - 1].lap + 1);
    return l > kLaps ? kLaps : l;
  }

  const char* title() const override { return "RACE 2D"; }
  const char* help() const override {
    return "HAUT/BAS : gaz/frein | GAUCHE/DROITE : tourner | SEL : nitro";
  }

  void setInput(uint8_t held) override { inputHeld_ = held; }

 protected:
  void step() override;

 private:
  void placeOnGrid(Car& c, uint8_t slot);
  void updateNitro();
  void drive(Car& c, float throttle, float steer, bool boost);
  void aiDrive(Car& c);
  void collisions();
  void advanceProgress(Car& c);
  void finish(Car& c);
  uint8_t rankOf(const Car& c) const;
  float distToNext(const Car& c) const;

  Circuit circuit_;
  Car cars_[kNbCars]{};
  uint8_t inputHeld_ = 0;
  float nitro_ = kNitroMax;
  bool nitroActive_ = false;
  bool nitroLocked_ = false;
  uint8_t finishedCount_ = 0;
};

}  // namespace arcade