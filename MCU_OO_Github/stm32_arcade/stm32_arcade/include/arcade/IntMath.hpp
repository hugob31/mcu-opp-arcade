#pragma once
namespace arcade {

/** floor(a / b) pour b > 0, correct pour a négatif (la division C++ tronque vers 0). */
constexpr int floorDiv(int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }

/** Arrondi "moitié vers le haut" de a / b, équivalent entier de Java Math.round((double) a / b), b > 0. */
constexpr int roundDiv(int a, int b) { return floorDiv(2 * a + b, 2 * b); }

}  // namespace arcade
