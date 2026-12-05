#include <Arduino.h>
#include <esp_system.h>
#include "config.h"
#include "device.h"
#include "renderer.h"
#include "scene.h"

static uint16_t targetPixels[INTERNAL_W * INTERNAL_H];
static uint16_t displayPixels[INTERNAL_W * INTERNAL_H];
static uint32_t generation = 0;

static uint32_t makeRandomSeed() {
  uint32_t s = esp_random();
  s ^= millis() * 0x9e3779b9UL;
  s ^= (++generation) * 0x85ebca6bUL;
  return s ? s : 1;
}

static void printScene(const Scene& s) {
  Serial.printf("\nPocket DiT: Landscape Sampler\n");
  Serial.printf("hw=%s seed=%lu prior=%s sky=%s main=%s palette=%s\n", POCKET_DIT_HW_NAME, static_cast<unsigned long>(s.seed), layoutName(s.prior), skyName(s.sky), mainName(s.main), s.palette.name);
  Serial.print("mid=");
  for (int i = 0; i < s.midCount; ++i) {
    Serial.print(midName(s.mids[i]));
    Serial.print(i + 1 == s.midCount ? "\n" : ",");
  }
  Serial.print("fg=");
  for (int i = 0; i < s.foregroundCount; ++i) {
    Serial.print(foregroundName(s.foregrounds[i]));
    Serial.print(i + 1 == s.foregroundCount ? "\n" : ",");
  }
  Serial.print("details=");
  for (int i = 0; i < s.detailCount; ++i) {
    Serial.print(detailName(s.details[i]));
    Serial.print(i + 1 == s.detailCount ? "\n" : ",");
  }
  Serial.println("sampler=fake_gaussian_denoise");
}

static void generateNewImage(uint32_t seed) {
  Scene scene = buildScene(seed);
  printScene(scene);

  Buffer target{targetPixels, INTERNAL_W, INTERNAL_H};
  renderTarget(scene, target);

#if DENOISE_ANIMATED
  const uint8_t noise[] = {255, 225, 175, 95, 0};
  const uint8_t wait[] = {155, 185, 180, 145, 0};
  for (int i = 0; i < DENOISE_FRAME_COUNT; ++i) {
    drawDenoiseFrame(targetPixels, displayPixels, INTERNAL_W, INTERNAL_H, noise[i], seed ^ (0x10001UL * (i + 1)));
    presentBuffer(displayPixels, INTERNAL_W, INTERNAL_H);
    if (wait[i]) delay(wait[i]);
  }
#endif
  presentBuffer(targetPixels, INTERNAL_W, INTERNAL_H);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  initDevice();
  generateNewImage(makeRandomSeed());
}

void loop() {
  if (anyButtonPressed()) generateNewImage(makeRandomSeed());
  delay(8);
}
