#pragma once

#include <Arduino.h>
#include "config.h"
#include "scene.h"

struct Buffer {
  uint16_t* pixels;
  int w;
  int h;
};

uint16_t mixColor(uint16_t a, uint16_t b, uint8_t t);
uint16_t darken(uint16_t color, uint8_t amount);
uint16_t lighten(uint16_t color, uint8_t amount);
void renderTarget(const Scene& scene, Buffer& buf);
void drawDenoiseFrame(const uint16_t* target, uint16_t* out, int w, int h, uint8_t noiseAmount, uint32_t frameSeed);
