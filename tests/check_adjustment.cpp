#include "../src/gesture.h"
#include "../src/animation.h"
#include <cstdio>
#include <cmath>
int main() {
  int failures = 0;
  auto check = [&](bool ok, const char* label) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", label); failures += !ok; };
  check(HoldMs == 267 && ShrinkMs == 520, "hold 267 ms / shrink 520 ms");
  check(shrinkProgress(0) == 0 && shrinkProgress(1) == 1, "Bezier endpoints");
  double previous = 0;
  bool monotonic = true;
  for (int i=0;i<=1000;++i) {
    double t=i/1000., value=shrinkProgress(t);
    monotonic &= value >= previous && value >= 0 && value <= 1;
    previous=value;
  }
  check(monotonic, "Bezier monotonic no overshoot");
  check(std::abs(shrinkProgress(.395453125)-.15625)<.00001 &&
        std::abs(shrinkProgress(.462875)-.5)<.00001 &&
        std::abs(shrinkProgress(.548859375)-.84375)<.00001,
        "Bezier time-axis inversion at three independent points");
  Gesture g;
  g.sample(0,0,1000);
  bool early=false;
  for(int i=1;i<=10;++i) early |= g.sample(i%2 ? 40 : 0,0,1000+i*16);
  check(!early, "nine reversals do not trigger");
  check(g.sample(40,0,1176), "ten reversals trigger");
  check(!g.sample(40,0,1192), "stationary sample does not renew hold");
  for (int sign : {-1,1}) {
    Gesture circle; bool found=false;
    for (int i=0;i<100;++i) {
      double a=i*.016*7*6.283185307;
      found |= circle.sample(int(80*std::cos(a)),sign*int(80*std::sin(a)),1000+i*16);
    }
    check(found,"fast circle still triggers");
  }
  std::printf("FAILURES=%d\n",failures);
  return failures ? 1 : 0;
}
