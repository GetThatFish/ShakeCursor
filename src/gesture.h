#pragma once
#include <array>
#include <cmath>
#include <cstdint>

// Direction-change and speed criteria adapted from 0cch/ShakeToFindCursor (MIT).
class Gesture {
 public:
  void reset() { count_ = 0; ready_ = false; }
  bool sample(int x, int y, std::uint64_t time) {
    if (!ready_ || time <= previousTime_ || time - previousTime_ > 500) {
      reset();
      previousX_ = x; previousY_ = y; previousTime_ = time; ready_ = true;
      return false;
    }
    const double dx = double(x) - previousX_, dy = double(y) - previousY_;
    const auto dt = time - previousTime_;
    previousX_ = x; previousY_ = y; previousTime_ = time;
    if (count_ == history_.size()) {
      for (size_t i = 1; i < count_; ++i) history_[i - 1] = history_[i];
      --count_;
    }
    history_[count_++] = {dx, dy, dt, time};
    int lastX = 0, lastY = 0, changes = 0;
    double distance = 0;
    std::uint64_t duration = 0;
    for (size_t i = 0; i < count_; ++i) {
      const auto& m = history_[i];
      if (time - m.time >= 500) continue;
      const int sx = direction(m.dx), sy = direction(m.dy);
      if (sx && lastX && sx != lastX) ++changes;
      if (sy && lastY && sy != lastY) ++changes;
      if (sx) lastX = sx;
      if (sy) lastY = sy;
      distance += std::hypot(m.dx, m.dy);
      duration += m.dt;
    }
    // A stationary sample must not extend the hold using old shake history.
    return (direction(dx) || direction(dy)) && changes >= 10 && duration &&
           distance * 1000.0 / duration >= 800.0;
  }
 private:
  static int direction(double d) { return d >= 2 ? 1 : d <= -2 ? -1 : 0; }
  struct Move { double dx, dy; std::uint64_t dt, time; };
  std::array<Move, 32> history_{};
  size_t count_ = 0;
  int previousX_ = 0, previousY_ = 0;
  std::uint64_t previousTime_ = 0;
  bool ready_ = false;
};
