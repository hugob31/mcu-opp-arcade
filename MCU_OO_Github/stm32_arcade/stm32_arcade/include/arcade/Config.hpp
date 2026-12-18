#pragma once
#include <cstdint>
#include "gfx/Gfx.hpp"

namespace arcade {
namespace cfg {

// Terrain logique : identique à Game.getLogicalWidth()/getLogicalHeight() de la version Java.
// Rendu en 1:1 (1 unité logique = 1 pixel) centré sur l'écran 800x480 -> physique entière, aucun flottant.
inline constexpr int kFieldW = 560;
inline constexpr int kFieldH = 380;
inline constexpr int kFieldX = (gfx::kScreenW - kFieldW) / 2;   // 120
inline constexpr int kFieldY = 50;

// Boucle de jeu à pas fixe : Timer(30, ...) du Controller Java.
inline constexpr uint32_t kTickMs = 30;
inline constexpr uint8_t kMaxCatchUp = 4;         // anti "spirale de la mort" : max 4 ticks de rattrapage

inline constexpr uint8_t kLongPressTicks = 34;    // ~1 s : retour au menu
inline constexpr uint8_t kFireRepeatTicks = 8;    // tir automatique quand SEL reste appuyé

inline constexpr int kPawnStep = 10;              // Sprite.STEP en Java

}  // namespace cfg

namespace color {
// Couleurs reprises de View.java (RGB565).
inline constexpr gfx::Color kDark = gfx::rgb(30, 30, 35);
inline constexpr gfx::Color kField = gfx::rgb(255, 255, 255);
inline constexpr gfx::Color kBorder = gfx::rgb(128, 128, 128);
inline constexpr gfx::Color kStatus = gfx::rgb(50, 255, 50);
inline constexpr gfx::Color kHelp = gfx::rgb(192, 192, 192);
inline constexpr gfx::Color kAccent = gfx::rgb(0, 150, 255);
inline constexpr gfx::Color kWhite = gfx::rgb(255, 255, 255);
inline constexpr gfx::Color kBlack = gfx::rgb(0, 0, 0);
inline constexpr gfx::Color kRed = gfx::rgb(255, 0, 0);
}  // namespace color
}  // namespace arcade
