#pragma once

#include <Arduino.h>

class Rng {
 public:
  explicit Rng(uint32_t seed = 1) { reseed(seed); }
  void reseed(uint32_t seed);
  uint32_t nextU32();
  int range(int lo, int hi);
  bool chance(uint8_t percent);
  template <typename T>
  T pick(const T* values, int count) {
    return values[range(0, count - 1)];
  }

 private:
  uint32_t state_;
};
