#pragma once
#include <algorithm>

constexpr unsigned HoldMs = 267;
constexpr unsigned ShrinkMs = 520;

inline double shrinkProgress(double progress) {
  if (progress <= 0) return 0;
  if (progress >= 1) return 1;
  double low = 0, high = 1;
  // Invert the Bezier x coordinate so progress denotes elapsed time.
  for (int i = 0; i < 20; ++i) {
    const double t = (low + high) * 0.5, u = 1 - t;
    const double x = 3 * u * u * t * 0.9 + 3 * u * t * t * 0.001 + t * t * t;
    if (x < progress) low = t;
    else high = t;
  }
  const double t = (low + high) * 0.5;
  return t * t * (3 - 2 * t);
}
