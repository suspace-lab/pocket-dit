#include "device.h"

#if defined(POCKET_DIT_CARDPUTER_ADV)
#include <M5Cardputer.h>
#else
#include <M5Unified.h>
#endif

static uint32_t lastPressMs = 0;

static uint16_t swapBytes565(uint16_t c) {
  return (c << 8) | (c >> 8);
}

static uint16_t swapRedBlue565(uint16_t c) {
  return (c & 0x07E0) | ((c & 0x001F) << 11) | ((c & 0xF800) >> 11);
}

static uint16_t toDisplayColor(uint16_t c) {
#if POCKET_DIT_PUSH_RB_SWAP
  c = swapRedBlue565(c);
#endif
#if POCKET_DIT_PUSH_BYTE_SWAP
  c = swapBytes565(c);
#endif
  return c;
}

void initDevice() {
#if defined(POCKET_DIT_CARDPUTER_ADV)
  M5Cardputer.begin();
  M5Cardputer.Display.setBrightness(90);
  M5Cardputer.Display.fillScreen(TFT_BLACK);
#else
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(90);
  M5.Display.fillScreen(TFT_BLACK);
#endif
}

bool anyButtonPressed() {
  bool pressed = false;
#if defined(POCKET_DIT_CARDPUTER_ADV)
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) pressed = true;
  if (M5Cardputer.BtnA.wasPressed()) pressed = true;
#else
  M5.update();
  if (M5.BtnA.wasPressed()) pressed = true;
  if (M5.BtnB.wasPressed()) pressed = true;
  if (M5.BtnPWR.wasClicked() || M5.BtnPWR.wasPressed()) pressed = true;
#endif
  uint32_t now = millis();
  if (pressed && now - lastPressMs > BUTTON_DEBOUNCE_MS) {
    lastPressMs = now;
    return true;
  }
  return false;
}

void presentBuffer(const uint16_t* pixels, int w, int h) {
#if defined(POCKET_DIT_CARDPUTER_ADV)
  auto& display = M5Cardputer.Display;
#else
  auto& display = M5.Display;
#endif
  int sw = display.width();
  int sh = display.height();
  int scale = min(sw / w, sh / h);
  if (scale < 1) scale = 1;
  int drawW = w * scale;
  int drawH = h * scale;
  int ox = (sw - drawW) / 2;
  int oy = (sh - drawH) / 2;

  display.startWrite();
  display.fillScreen(TFT_BLACK);
  static uint16_t lineBuf[INTERNAL_W * 4];
  int maxLine = min(static_cast<int>(sizeof(lineBuf) / sizeof(lineBuf[0])), drawW);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w && x * scale < maxLine; ++x) {
      uint16_t c = toDisplayColor(pixels[y * w + x]);
      for (int sx = 0; sx < scale && x * scale + sx < maxLine; ++sx) {
        lineBuf[x * scale + sx] = c;
      }
    }
    for (int sy = 0; sy < scale; ++sy) display.pushImage(ox, oy + y * scale + sy, maxLine, 1, lineBuf);
  }
  display.endWrite();
}
