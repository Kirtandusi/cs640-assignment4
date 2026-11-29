#pragma once

#include <stdint.h>

// Access under the receiver mutex together with the accepted sequence and queue.
struct WindowRepeat {
  uint32_t zeroAck = 0;
  uint32_t started = 0;
  bool waiting = false;
  bool running = false;

  void advertised(uint32_t ack, unsigned window, uint32_t now) {
    if (window == 0) {
      zeroAck = ack;
      waiting = true;
      running = false;
    } else if (waiting && !running) {
      started = now;
      running = true;
    }
  }

  bool accept(uint32_t seq) {
    if (!waiting || seq <= zeroAck) return false;
    waiting = running = false;
    return true;
  }

  bool due(uint32_t now) {
    if (!running || now - started < 500) return false;
    started = now;
    return true;
  }
};
