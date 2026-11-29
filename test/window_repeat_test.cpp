#include "window_repeat.h"
#include <cassert>

int main() {
  WindowRepeat repeat;
  repeat.advertised(8, 0, 10);
  assert(!repeat.due(900));
  repeat.advertised(8, 1, 1000);
  repeat.advertised(8, 2, 1100);
  assert(!repeat.accept(8));
  assert(!repeat.due(1499));
  assert(repeat.due(1500));
  repeat.advertised(8, 2, 1503);
  assert(!repeat.due(1999));
  assert(repeat.due(2000));
  assert(repeat.accept(9));
  assert(!repeat.due(2500));
  repeat.advertised(9, 0, 2600);
  assert(repeat.zeroAck == 9);
  repeat.advertised(9, 1, UINT32_MAX - 99);
  assert(!repeat.due(399));
  assert(repeat.due(400));
}
