#pragma once

#include <Arduino.h>
#include "config.h"

void initDevice();
bool anyButtonPressed();
void presentBuffer(const uint16_t* pixels, int w, int h);
