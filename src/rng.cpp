#include "rng.h"

void Rng::reseed(uint32_t seed) {
  state_ = seed ? seed : 0x6d2b79f5UL;
}

uint32_t Rng::nextU32() {
  uint32_t x = state_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  state_ = x ? x : 0x6d2b79f5UL;
  return state_;
}

int Rng::range(int lo, int hi) {
  if (hi <= lo) return lo;
  return lo + static_cast<int>(nextU32() % static_cast<uint32_t>(hi - lo + 1));
}

bool Rng::chance(uint8_t percent) {
  return range(0, 99) < percent;
}
