#include "renderer.h"
#include "rng.h"

struct Pt {
  int x;
  int y;
};

static uint8_t r5(uint16_t c) { return (c >> 11) & 31; }
static uint8_t g6(uint16_t c) { return (c >> 5) & 63; }
static uint8_t b5(uint16_t c) { return c & 31; }
static uint16_t pack565(uint8_t r, uint8_t g, uint8_t b) { return (r << 11) | (g << 5) | b; }

uint16_t mixColor(uint16_t a, uint16_t b, uint8_t t) {
  uint16_t inv = 255 - t;
  return pack565((r5(a) * inv + r5(b) * t) / 255, (g6(a) * inv + g6(b) * t) / 255, (b5(a) * inv + b5(b) * t) / 255);
}

uint16_t darken(uint16_t color, uint8_t amount) {
  uint16_t inv = 255 - amount;
  return pack565(r5(color) * inv / 255, g6(color) * inv / 255, b5(color) * inv / 255);
}

uint16_t lighten(uint16_t color, uint8_t amount) {
  return pack565(r5(color) + (31 - r5(color)) * amount / 255, g6(color) + (63 - g6(color)) * amount / 255, b5(color) + (31 - b5(color)) * amount / 255);
}

static void setPixel(Buffer& b, int x, int y, uint16_t c) {
  if (x >= 0 && y >= 0 && x < b.w && y < b.h) b.pixels[y * b.w + x] = c;
}

static void hline(Buffer& b, int x0, int x1, int y, uint16_t c) {
  if (y < 0 || y >= b.h) return;
  if (x0 > x1) {
    int t = x0;
    x0 = x1;
    x1 = t;
  }
  if (x1 < 0 || x0 >= b.w) return;
  x0 = max(0, x0);
  x1 = min(b.w - 1, x1);
  for (int x = x0; x <= x1; ++x) b.pixels[y * b.w + x] = c;
}

static void fillRect(Buffer& b, int x, int y, int w, int h, uint16_t c) {
  for (int yy = y; yy < y + h; ++yy) hline(b, x, x + w - 1, yy, c);
}

static void fillPoly(Buffer& b, const Pt* pts, int n, uint16_t c);

static void line(Buffer& b, int x0, int y0, int x1, int y1, uint16_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (true) {
    setPixel(b, x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

static void thickLine(Buffer& b, int x0, int y0, int x1, int y1, int thickness, uint16_t c) {
  int dx = x1 - x0;
  int dy = y1 - y0;
  int len = max(1, max(abs(dx), abs(dy)));
  int px = -dy * thickness / len;
  int py = dx * thickness / len;
  Pt p[] = {{x0 - px, y0 - py}, {x0 + px, y0 + py}, {x1 + px, y1 + py}, {x1 - px, y1 - py}};
  fillPoly(b, p, 4, c);
}

static void fillPoly(Buffer& b, const Pt* pts, int n, uint16_t c) {
  if (n < 3) return;
  int minY = b.h - 1, maxY = 0;
  for (int i = 0; i < n; ++i) {
    minY = min(minY, pts[i].y);
    maxY = max(maxY, pts[i].y);
  }
  minY = max(0, minY);
  maxY = min(b.h - 1, maxY);
  int nodes[12];
  for (int y = minY; y <= maxY; ++y) {
    int count = 0;
    for (int i = 0, j = n - 1; i < n; j = i++) {
      int yi = pts[i].y, yj = pts[j].y;
      if ((yi < y && yj >= y) || (yj < y && yi >= y)) {
        nodes[count++] = pts[i].x + (y - yi) * (pts[j].x - pts[i].x) / (yj - yi);
        if (count >= 12) break;
      }
    }
    for (int i = 1; i < count; ++i) {
      int v = nodes[i];
      int k = i - 1;
      while (k >= 0 && nodes[k] > v) {
        nodes[k + 1] = nodes[k];
        --k;
      }
      nodes[k + 1] = v;
    }
    for (int i = 0; i + 1 < count; i += 2) hline(b, nodes[i], nodes[i + 1], y, c);
  }
}

static void fillCircle(Buffer& b, int cx, int cy, int r, uint16_t c) {
  for (int y = -r; y <= r; ++y) {
    int xx = 0;
    while (xx * xx + y * y <= r * r) ++xx;
    hline(b, cx - xx, cx + xx, cy + y, c);
  }
}

static void verticalGradient(Buffer& b, uint16_t top, uint16_t bottom) {
  for (int y = 0; y < b.h; ++y) {
    uint8_t t = y * 255 / max(1, b.h - 1);
    hline(b, 0, b.w - 1, y, mixColor(top, bottom, t));
  }
}

static bool hasDetail(const Scene& s, DetailToken token) {
  for (int i = 0; i < s.detailCount; ++i) {
    if (s.details[i] == token) return true;
  }
  return false;
}

static bool hasFg(const Scene& s, ForegroundToken token) {
  for (int i = 0; i < s.foregroundCount; ++i) {
    if (s.foregrounds[i] == token) return true;
  }
  return false;
}

static bool hasMid(const Scene& s, MidToken token) {
  for (int i = 0; i < s.midCount; ++i) {
    if (s.mids[i] == token) return true;
  }
  return false;
}

static bool isSpecialPrior(LayoutPrior prior) {
  return prior == PRIOR_NEON_DESERT_ROAD ||
         prior == PRIOR_AURORA_GLACIER ||
         prior == PRIOR_NEON_VOLCANO_ISLAND ||
         prior == PRIOR_CRYSTAL_CAVE ||
         prior == PRIOR_FLOATING_ISLANDS ||
         prior == PRIOR_WATERFALL_CANYON ||
         prior == PRIOR_ALIEN_PLANET ||
         prior == PRIOR_RETRO_GRID_HORIZON;
}

static void drawSkyByToken(Buffer& b, const Scene& s) {
  verticalGradient(b, s.palette.skyTop, s.palette.skyBottom);
  if (s.sky == SKY_STORMY) {
    for (int y = 0; y < b.h; ++y) hline(b, 0, b.w - 1, y, mixColor(b.pixels[y * b.w], darken(s.palette.skyTop, 120), y * 80 / b.h));
  }
  if (s.sky == SKY_AURORA) {
    for (int band = 0; band < 3; ++band) {
      int y0 = b.h * (12 + band * 8) / 100;
      uint16_t aurora = band == 1 ? s.palette.neonAccent : mixColor(s.palette.neonAccent, s.palette.skyBottom, 80);
      for (int x = 0; x < b.w; x += 3) {
        int y = y0 + ((x * (band + 2) + s.seed) % 13) - 6;
        fillRect(b, x, y, 3, 2, mixColor(aurora, s.palette.skyTop, 90));
        if (band == 1) fillRect(b, x, y + 2, 3, 2, mixColor(aurora, s.palette.skyTop, 145));
      }
    }
  }
}

static void drawRidges(Buffer& b, const Scene& s, int yBase, int amp, uint16_t c) {
  Pt poly[18];
  int n = 0;
  poly[n++] = {0, b.h};
  poly[n++] = {0, yBase};
  Rng rng(s.seed ^ yBase ^ c);
  for (int x = 0; x <= b.w; x += max(8, b.w / 12)) {
    int y = yBase - rng.range(0, amp);
    poly[n++] = {min(x, b.w - 1), y};
  }
  poly[n++] = {b.w - 1, yBase + rng.range(-2, 4)};
  poly[n++] = {b.w - 1, b.h};
  fillPoly(b, poly, n, c);
}

static void drawSnowPeaks(Buffer& b, const Scene& s) {
  Rng rng(s.seed ^ 0x5011);
  drawRidges(b, s, s.skyHeight + b.h / 9, b.h / 7, mixColor(s.palette.mountainLight, s.palette.fog, 90));
  for (int i = 0; i < s.peakCount; ++i) {
    int cx = (i == 0) ? s.mainPeakX : rng.range(-b.w / 8, b.w + b.w / 8);
    int base = rng.range(b.h * 58 / 100, b.h * 76 / 100);
    int height = rng.range(b.h * 34 / 100, b.h * 58 / 100);
    int half = rng.range(b.w * 14 / 100, b.w * 27 / 100);
    Pt left[] = {{cx, base - height}, {cx - half, base}, {cx, base}};
    Pt right[] = {{cx, base - height}, {cx, base}, {cx + half, base}};
    fillPoly(b, left, 3, s.palette.mountainLight);
    fillPoly(b, right, 3, s.palette.mountainDark);
    Pt snow[] = {{cx, base - height}, {cx - half / 4, base - height / 2}, {cx + half / 5, base - height / 3}};
    fillPoly(b, snow, 3, s.palette.snow);
  }
}

static void drawJaggedMountains(Buffer& b, const Scene& s) {
  drawRidges(b, s, s.skyHeight + b.h / 6, b.h / 3, s.palette.mountainDark);
  drawRidges(b, s, s.skyHeight + b.h / 4, b.h / 5, mixColor(s.palette.mountainDark, s.palette.mountainLight, 80));
}

static void drawCanyonWalls(Buffer& b, const Scene& s) {
  int vx = s.vanishingX, vy = s.vanishingY;
  Pt left[] = {{0, b.h}, {0, b.h * 32 / 100}, {vx - b.w / 10, vy}, {vx - b.w / 18, b.h}};
  Pt right[] = {{b.w - 1, b.h}, {b.w - 1, b.h * 30 / 100}, {vx + b.w / 8, vy}, {vx + b.w / 16, b.h}};
  fillPoly(b, left, 4, s.palette.cliffLight);
  fillPoly(b, right, 4, s.palette.cliffDark);
  Pt floor[] = {{vx - b.w / 18, b.h}, {vx - b.w / 18, vy + b.h / 8}, {vx + b.w / 18, vy + b.h / 8}, {vx + b.w / 18, b.h}};
  fillPoly(b, floor, 4, darken(s.palette.cliffDark, 40));
}

static void drawDesertMesas(Buffer& b, const Scene& s) {
  int y = s.skyHeight + b.h / 20;
  Pt p[] = {
      {0, b.h}, {0, y + b.h / 8}, {b.w / 8, y + b.h / 8}, {b.w / 8, y},
      {b.w / 3, y}, {b.w / 3, y + b.h / 9}, {b.w * 2 / 3, y + b.h / 9},
      {b.w * 2 / 3, y - b.h / 16}, {b.w * 7 / 8, y - b.h / 16},
      {b.w * 7 / 8, y + b.h / 7}, {b.w - 1, y + b.h / 7}, {b.w - 1, b.h}};
  fillPoly(b, p, 12, s.palette.cliffLight);
}

static void drawForest(Buffer& b, const Scene& s, bool redwood) {
  Rng rng(s.seed ^ (redwood ? 0xceda : 0x91f0));
  drawRidges(b, s, s.skyHeight + b.h / 7, b.h / 7, s.palette.forestFar);
  int count = map(s.treeDensity, 45, 82, b.w / 9, b.w / 4);
  for (int i = 0; i < count; ++i) {
    int x = rng.range(-4, b.w + 4);
    int ground = rng.range(b.h * 52 / 100, b.h);
    int h = redwood ? rng.range(b.h / 2, b.h + b.h / 5) : rng.range(b.h / 5, b.h / 2);
    uint16_t trunk = i % 3 ? s.palette.forestNear : darken(s.palette.forestNear, 55);
    if (redwood) {
      int tw = rng.range(2, max(2, b.w / 40));
      fillRect(b, x, ground - h, tw, h, trunk);
      if (tw > 2) fillRect(b, x, ground - h, 1, h, mixColor(trunk, s.palette.neonAccent, 70));
    } else {
      Pt t[] = {{x, ground - h}, {x - h / 5, ground}, {x + h / 5, ground}};
      fillPoly(b, t, 3, trunk);
      fillRect(b, x - 1, ground - h / 3, 2, h / 3, darken(s.palette.forestNear, 85));
    }
  }
}

static void drawCoast(Buffer& b, const Scene& s) {
  int dir = s.diagonalDirection;
  int topX = dir > 0 ? b.w * 18 / 100 : b.w * 82 / 100;
  int botX = dir > 0 ? b.w * 72 / 100 : b.w * 28 / 100;
  Pt ocean[] = {{topX, s.skyHeight - b.h / 14}, {dir > 0 ? b.w - 1 : 0, s.skyHeight}, {dir > 0 ? b.w - 1 : 0, b.h - 1}, {botX, b.h - 1}};
  fillPoly(b, ocean, 4, s.palette.water);
  Pt beach[] = {{topX - dir * b.w / 20, s.skyHeight + b.h / 9}, {topX + dir * b.w / 18, s.skyHeight}, {botX + dir * b.w / 11, b.h}, {botX - dir * b.w / 11, b.h}};
  fillPoly(b, beach, 4, s.palette.beach);
  Pt cliff[] = {{dir > 0 ? 0 : b.w - 1, s.skyHeight - b.h / 9}, {topX, s.skyHeight - b.h / 14}, {botX, b.h}, {dir > 0 ? 0 : b.w - 1, b.h}};
  fillPoly(b, cliff, 4, s.palette.cliffLight);
}

static void drawSeaStacks(Buffer& b, const Scene& s) {
  drawCoast(b, s);
  Rng rng(s.seed ^ 0x5ea);
  for (int i = 0; i < 4; ++i) {
    int x = rng.range(b.w * 35 / 100, b.w * 85 / 100);
    int h = rng.range(b.h / 8, b.h / 3);
    int y = rng.range(s.skyHeight + b.h / 10, b.h * 75 / 100);
    Pt p[] = {{x - h / 5, y + h}, {x - h / 8, y + h / 4}, {x, y}, {x + h / 6, y + h}};
    fillPoly(b, p, 4, darken(s.palette.rock, i * 18));
  }
}

static void drawMainByToken(Buffer& b, const Scene& s) {
  switch (s.main) {
    case MAIN_SNOW_PEAKS: if (RENDER_MAIN_SNOW_PEAKS) drawSnowPeaks(b, s); break;
    case MAIN_JAGGED_MOUNTAINS: if (RENDER_MAIN_JAGGED_MOUNTAINS) drawJaggedMountains(b, s); break;
    case MAIN_DISTANT_RIDGES: if (RENDER_MAIN_DISTANT_RIDGES) drawRidges(b, s, s.skyHeight + b.h / 7, b.h / 8, s.palette.mountainLight); break;
    case MAIN_CANYON_WALLS: if (RENDER_MAIN_CANYON_WALLS) drawCanyonWalls(b, s); break;
    case MAIN_REDWOOD_FOREST: if (RENDER_MAIN_REDWOOD_FOREST) drawForest(b, s, true); break;
    case MAIN_PINE_FOREST: if (RENDER_MAIN_PINE_FOREST) drawForest(b, s, false); break;
    case MAIN_COASTAL_CLIFFS: if (RENDER_MAIN_COASTAL_CLIFFS) drawCoast(b, s); break;
    case MAIN_SEA_STACKS: if (RENDER_MAIN_SEA_STACKS) drawSeaStacks(b, s); break;
    case MAIN_DESERT_MESAS: if (RENDER_MAIN_DESERT_MESAS) { drawDesertMesas(b, s); drawCanyonWalls(b, s); } break;
  }
}

static void drawWaterPath(Buffer& b, const Scene& s, uint16_t c, int width) {
  int vx = s.vanishingX, vy = s.vanishingY;
  int m = s.waterMouthX;
  for (int y = vy; y < b.h; ++y) {
    int t = (y - vy) * 255 / max(1, b.h - vy);
    int center = (vx * (255 - t) + m * t) / 255 + ((y * 7 + s.seed) % max(2, b.w / 15)) - b.w / 30;
    int half = width + (t * b.w / 15) / 255;
    hline(b, center - half, center + half, y, c);
    if ((y & 15) == 0 && half > 2) fillRect(b, center - half / 3, y, max(2, half / 2), 2, s.palette.waterLight);
  }
}

static void drawMidgroundByTokens(Buffer& b, const Scene& s) {
  Rng rng(s.seed ^ 0x4f6d);
  for (int i = 0; i < s.midCount; ++i) {
    switch (s.mids[i]) {
      case MID_V_VALLEY: {
        if (!RENDER_MID_V_VALLEY) break;
        Pt v[] = {{0, b.h}, {s.vanishingX - b.w / 16, s.vanishingY}, {s.vanishingX, b.h}};
        Pt r[] = {{b.w - 1, b.h}, {s.vanishingX + b.w / 14, s.vanishingY}, {s.vanishingX, b.h}};
        fillPoly(b, v, 3, s.palette.cliffLight);
        fillPoly(b, r, 3, s.palette.cliffDark);
        break;
      }
      case MID_FOREST_CORRIDOR: if (RENDER_MID_FOREST_CORRIDOR) drawWaterPath(b, s, darken(s.palette.forestNear, 75), b.w / 80 + 1); break;
      case MID_DIAGONAL_COASTLINE: if (RENDER_MID_DIAGONAL_COASTLINE) drawCoast(b, s); break;
      case MID_LAKE_BASIN: {
        if (!RENDER_MID_LAKE_BASIN) break;
        Pt lake[] = {{b.w / 7, b.h * 60 / 100}, {b.w * 6 / 7, b.h * 58 / 100}, {b.w - 1, b.h}, {0, b.h}};
        fillPoly(b, lake, 4, s.palette.water);
        fillRect(b, b.w / 6, b.h * 60 / 100, b.w * 2 / 3, 2, mixColor(s.palette.waterLight, s.palette.water, 90));
        break;
      }
      case MID_WINDING_RIVER: if (RENDER_MID_WINDING_RIVER) drawWaterPath(b, s, s.palette.water, b.w / 90 + 1); break;
      case MID_CREEK_PATH: if (RENDER_MID_CREEK_PATH) drawWaterPath(b, s, s.palette.water, b.w / 110 + 1); break;
      case MID_BEACH_STRIP: if (RENDER_MID_BEACH_STRIP) fillRect(b, 0, b.h * 72 / 100, b.w, b.h / 5, s.palette.beach); break;
      case MID_MIST_BANDS:
        if (!RENDER_MID_MIST_BANDS) break;
        for (int y = s.skyHeight; y < b.h * 68 / 100; y += max(7, b.h / 11)) {
          int offset = ((y * 13 + s.seed) % max(8, b.w / 5)) - b.w / 10;
          for (int x = offset; x < b.w; x += max(24, b.w / 4)) {
            fillRect(b, x, y, rng.range(b.w / 6, b.w / 3), 2, mixColor(s.palette.fog, s.palette.skyBottom, 95));
            if (rng.chance(45)) fillRect(b, x + b.w / 12, y + 2, b.w / 6, 2, mixColor(s.palette.fog, s.palette.skyBottom, 130));
          }
        }
        break;
      case MID_ROCKY_SLOPE: {
        if (!RENDER_MID_ROCKY_SLOPE) break;
        Pt p[] = {{0, b.h}, {b.w * 30 / 100, s.skyHeight + b.h / 7}, {b.w, b.h}};
        fillPoly(b, p, 3, s.palette.cliffDark);
        break;
      }
    }
  }
}

static void drawForegroundByTokens(Buffer& b, const Scene& s) {
  for (int i = 0; i < s.foregroundCount; ++i) {
    switch (s.foregrounds[i]) {
      case FG_RIVER: if (RENDER_FG_RIVER) drawWaterPath(b, s, s.palette.water, b.w / 55 + 1); break;
      case FG_CREEK: if (RENDER_FG_CREEK) drawWaterPath(b, s, s.palette.water, b.w / 85 + 1); break;
      case FG_LAKE:
      case FG_ICE_LAKE: {
        if ((s.foregrounds[i] == FG_LAKE && !RENDER_FG_LAKE) || (s.foregrounds[i] == FG_ICE_LAKE && !RENDER_FG_ICE_LAKE)) break;
        Pt p[] = {{0, b.h * 67 / 100}, {b.w - 1, b.h * 64 / 100}, {b.w - 1, b.h - 1}, {0, b.h - 1}};
        fillPoly(b, p, 4, s.foregrounds[i] == FG_ICE_LAKE ? mixColor(s.palette.water, s.palette.snow, 95) : s.palette.water);
        break;
      }
      case FG_OCEAN_WAVES:
        if (RENDER_FG_OCEAN_WAVES) fillRect(b, 0, b.h * 64 / 100, b.w, b.h * 36 / 100, s.palette.water);
        break;
      case FG_BEACH:
        if (RENDER_FG_BEACH) fillRect(b, 0, b.h * 78 / 100, b.w, b.h * 22 / 100, s.palette.beach);
        break;
      case FG_ROCKS: {
        if (!RENDER_FG_ROCKS) break;
        Rng rng(s.seed ^ 0xabc);
        for (int k = 0; k < b.w / 18; ++k) {
          int x = rng.range(0, b.w - 4);
          int y = rng.range(b.h * 68 / 100, b.h - 2);
          int w = rng.range(2, max(3, b.w / 32));
          uint16_t c = k & 1 ? s.palette.rock : darken(s.palette.rock, 45);
          fillRect(b, x, y, w, 2, c);
          if (rng.chance(45)) fillRect(b, x + 1, y - 1, max(1, w - 1), 1, lighten(c, 18));
          if (rng.chance(55)) fillRect(b, x + 1, y + 2, w + 1, 1, darken(c, 55));
        }
        break;
      }
      case FG_GRASS:
        if (RENDER_FG_GRASS) fillRect(b, 0, b.h * 82 / 100, b.w, b.h * 18 / 100, darken(s.palette.forestFar, 30));
        break;
      case FG_SNOW_FIELD:
        if (RENDER_FG_SNOW_FIELD) fillRect(b, 0, b.h * 70 / 100, b.w, b.h * 30 / 100, s.palette.snow);
        break;
      case FG_TREE_ROOTS:
        if (RENDER_FG_TREE_ROOTS) {
          int step = max(10, b.w / 6);
          for (int x = 0; x < b.w; x += step) thickLine(b, x, b.h - 4, s.vanishingX, b.h * 80 / 100, max(1, b.w / 120), darken(s.palette.forestNear, 75));
        }
        break;
      case FG_FALLEN_LOGS:
        if (RENDER_FG_FALLEN_LOGS) {
          thickLine(b, b.w / 12, b.h * 84 / 100, b.w * 2 / 3, b.h * 78 / 100, max(2, b.w / 80), s.palette.cliffLight);
          thickLine(b, b.w / 5, b.h * 91 / 100, b.w * 9 / 10, b.h * 86 / 100, max(2, b.w / 90), s.palette.cliffDark);
        }
        break;
      case FG_PINE_SILHOUETTES: {
        if (!RENDER_FG_PINE_SILHOUETTES) break;
        for (int x = 0; x < b.w; x += max(7, b.w / 15)) {
          int h = (x * 5 + s.seed) % max(8, b.h / 3) + b.h / 5;
          Pt p[] = {{x, b.h - h}, {x - h / 5, b.h}, {x + h / 5, b.h}};
          fillPoly(b, p, 3, darken(s.palette.forestNear, 85));
        }
        break;
      }
    }
  }
}

static void drawCloudCluster(Buffer& b, int x, int y, int w, const Palette& p) {
  int h = max(2, w / 7);
  fillRect(b, x, y, w, h, p.cloudBase);
  fillRect(b, x + w / 5, y - w / 12, w / 2, max(2, w / 6), p.cloudBase);
  fillRect(b, x + w / 8, y, w * 3 / 4, 2, p.cloudHighlight);
}

static int cityBaseY(const Buffer& b, const Scene& s) {
  if (hasFg(s, FG_LAKE) || hasFg(s, FG_ICE_LAKE) || hasFg(s, FG_OCEAN_WAVES)) return b.h * 66 / 100;
  if (hasFg(s, FG_BEACH)) return b.h * 76 / 100;
  return b.h * 78 / 100;
}

static void drawCitySkyline(Buffer& b, const Scene& s) {
  int baseY = cityBaseY(b, s);
  int x = 0;
  while (x < b.w) {
    int w = max(4, static_cast<int>((static_cast<uint32_t>(x * 7) + s.seed) % static_cast<uint32_t>(max(5, b.w / 12))) + b.w / 24);
    int h = max(8, static_cast<int>((static_cast<uint32_t>(x * 11) + s.seed) % static_cast<uint32_t>(max(10, b.h / 4))) + b.h / 10);
    fillRect(b, x, baseY - h, min(w, b.w - x), h, s.palette.cliffDark);
    if ((x / max(1, w)) % 2 == 0) fillRect(b, x + 1, baseY - h + 2, max(1, min(w - 2, 2)), max(2, h / 4), s.palette.neonAccent);
    x += w - 1;
  }
}

static void drawCityBridge(Buffer& b, const Scene& s) {
  int y = cityBaseY(b, s) - b.h / 18;
  fillRect(b, b.w / 8, y, b.w * 3 / 4, max(2, b.h / 32), s.palette.cliffLight);
  fillRect(b, b.w / 4, y - b.h / 8, 4, b.h / 8, s.palette.cliffDark);
  fillRect(b, b.w * 3 / 4, y - b.h / 8, 4, b.h / 8, s.palette.cliffDark);
  fillRect(b, b.w / 4 - 4, y - b.h / 8, 12, 2, s.palette.neonAccent);
  fillRect(b, b.w * 3 / 4 - 4, y - b.h / 8, 12, 2, s.palette.neonAccent);
  for (int x = b.w / 5; x < b.w * 4 / 5; x += max(8, b.w / 12)) {
    fillRect(b, x, y + 2, 2, b.h / 12, s.palette.cliffDark);
  }
}

static void drawCityTower(Buffer& b, const Scene& s) {
  int baseY = cityBaseY(b, s);
  int h = max(18, b.h / 3);
  int x = s.focalX - 3;
  fillRect(b, x, baseY - h, 6, h, s.palette.cliffDark);
  fillRect(b, x - 2, baseY - h + 4, 10, 3, s.palette.cliffLight);
  fillRect(b, x + 1, baseY - h + 2, 2, h / 2, s.palette.neonAccent);
}

static void drawCityHarborCranes(Buffer& b, const Scene& s) {
  int baseY = cityBaseY(b, s);
  fillRect(b, 0, baseY, b.w, max(2, b.h / 28), darken(s.palette.cliffDark, 45));
  for (int i = 0; i < 3; ++i) {
    int x = b.w / 5 + i * b.w / 4;
    int top = baseY - b.h / 6;
    fillRect(b, x, top, 4, b.h / 6, s.palette.cliffDark);
    fillRect(b, x - b.w / 18, top, b.w / 7, 3, s.palette.cliffLight);
    fillRect(b, x + b.w / 15, top + 3, 2, b.h / 13, s.palette.neonAccent);
    fillRect(b, x - b.w / 24, top + b.h / 18, b.w / 15, 2, darken(s.palette.cliffDark, 35));
  }
}

static void drawCityCanalBlocks(Buffer& b, const Scene& s) {
  int baseY = cityBaseY(b, s);
  Pt canal[] = {{b.w / 3, baseY - b.h / 18}, {b.w * 2 / 3, baseY - b.h / 18}, {b.w * 3 / 4, b.h - 1}, {b.w / 4, b.h - 1}};
  fillPoly(b, canal, 4, s.palette.water);
  fillRect(b, b.w / 3, baseY, b.w / 3, 2, s.palette.waterLight);
  int x0 = b.w / 5;
  int y0 = baseY - b.h / 6;
  for (int row = 0; row < 2; ++row) {
    for (int col = 0; col < 3; ++col) {
      int x = x0 + col * b.w / 6 + row * 3;
      int y = y0 + row * b.h / 14;
      fillRect(b, x, y, b.w / 10, b.h / 14, s.palette.cliffDark);
      fillRect(b, x + 2, y + 2, 2, 2, s.palette.neonAccent);
    }
  }
}

static void drawCityItems(Buffer& b, const Scene& s) {
  if (!RENDER_DETAIL_CITY_ITEMS) return;
  if (hasDetail(s, DETAIL_CITY_SKYLINE)) drawCitySkyline(b, s);
  if (hasDetail(s, DETAIL_CITY_BRIDGE)) drawCityBridge(b, s);
  if (hasDetail(s, DETAIL_CITY_TOWER)) drawCityTower(b, s);
  if (hasDetail(s, DETAIL_CITY_HARBOR_CRANES)) drawCityHarborCranes(b, s);
  if (hasDetail(s, DETAIL_CITY_CANAL_BLOCKS)) drawCityCanalBlocks(b, s);
}

static void drawDesertRoad(Buffer& b, const Scene& s) {
  int vy = max(s.skyHeight + b.h / 10, s.vanishingY);
  int sunY = max(b.h / 6, vy - b.h / 5);
  int sunR = max(8, b.w / 10);
  if (s.sky == SKY_NIGHT) {
    fillCircle(b, s.vanishingX, sunY, sunR, s.palette.moonGlow);
    fillCircle(b, s.vanishingX, sunY, sunR - 2, s.palette.moonCore);
  } else {
    fillCircle(b, s.vanishingX, sunY, sunR + 2, s.palette.sunGlow);
    fillCircle(b, s.vanishingX, sunY, sunR, s.palette.sunCore);
  }
  Pt desert[] = {{0, vy - b.h / 18}, {b.w - 1, vy - b.h / 28}, {b.w - 1, b.h - 1}, {0, b.h - 1}};
  fillPoly(b, desert, 4, s.palette.cliffLight);
  Pt shoulderL[] = {{s.vanishingX - b.w / 16, vy}, {s.vanishingX - b.w / 10, vy + b.h / 8}, {0, b.h - 1}, {b.w / 4, b.h - 1}};
  Pt shoulderR[] = {{s.vanishingX + b.w / 16, vy}, {s.vanishingX + b.w / 10, vy + b.h / 8}, {b.w * 3 / 4, b.h - 1}, {b.w - 1, b.h - 1}};
  fillPoly(b, shoulderL, 4, darken(s.palette.cliffLight, 35));
  fillPoly(b, shoulderR, 4, darken(s.palette.cliffLight, 45));
  Pt road[] = {{s.vanishingX - b.w / 24, vy}, {s.vanishingX + b.w / 24, vy}, {b.w * 72 / 100, b.h - 1}, {b.w * 28 / 100, b.h - 1}};
  fillPoly(b, road, 4, darken(s.palette.cliffDark, 35));
  Pt lane[] = {{s.vanishingX - 1, vy + b.h / 10}, {s.vanishingX + 1, vy + b.h / 10}, {s.vanishingX + b.w / 34, b.h - 1}, {s.vanishingX - b.w / 34, b.h - 1}};
  fillPoly(b, lane, 4, mixColor(s.palette.sunCore, s.palette.neonAccent, 70));
  fillRect(b, 0, vy - 2, b.w, 2, darken(s.palette.cliffDark, 55));
}

static void drawCactus(Buffer& b, int x, int y, int h, uint16_t c) {
  int armY = y - h * 2 / 3;
  fillRect(b, x, y - h, 3, h, c);
  fillRect(b, x - 4, armY, 4, 2, c);
  fillRect(b, x - 2, armY - h / 8, 2, h / 8, c);
  fillRect(b, x + 3, armY + 2, 4, 2, c);
  fillRect(b, x + 5, armY - h / 10, 2, h / 10 + 2, c);
}

static void drawTelephonePoles(Buffer& b, const Scene& s) {
  int vy = max(s.vanishingY, s.skyHeight + b.h / 8);
  int prevLx = -1, prevLy = -1, prevRx = -1, prevRy = -1;
  for (int i = 0; i < 4; ++i) {
    int t = i * 255 / 3;
    int y = (vy * (255 - t) + (b.h - 1) * t) / 255;
    int xL = (s.vanishingX * (255 - t) + (b.w / 9) * t) / 255;
    int xR = (s.vanishingX * (255 - t) + (b.w * 8 / 9) * t) / 255;
    int h = max(4, (b.h - y) / 2);
    fillRect(b, xL, y - h, 2, h, s.palette.cliffDark);
    fillRect(b, xR, y - h, 2, h, s.palette.cliffDark);
    fillRect(b, xL - 2, y - h + 2, 6, 1, s.palette.cliffLight);
    fillRect(b, xR - 2, y - h + 2, 6, 1, s.palette.cliffLight);
    if (prevLx >= 0) {
      line(b, prevLx, prevLy, xL, y - h + 2, s.palette.cliffDark);
      line(b, prevRx, prevRy, xR, y - h + 2, s.palette.cliffDark);
    }
    prevLx = xL;
    prevLy = y - h + 2;
    prevRx = xR;
    prevRy = y - h + 2;
  }
}

static void drawVolcanoCone(Buffer& b, const Scene& s) {
  int cx = s.focalX;
  int base = b.h * 76 / 100;
  int h = b.h * 48 / 100;
  int half = b.w / 5;
  Pt left[] = {{cx, base - h}, {cx - half, base}, {cx, base}};
  Pt right[] = {{cx, base - h}, {cx, base}, {cx + half, base}};
  fillPoly(b, left, 3, s.palette.cliffLight);
  fillPoly(b, right, 3, s.palette.cliffDark);
  fillRect(b, cx - b.w / 22, base - h + 2, b.w / 11, 4, darken(s.palette.cliffDark, 50));
  fillRect(b, cx - b.w / 40, base - h + 3, b.w / 20, 2, s.palette.sunGlow);
}

static void drawLavaCracks(Buffer& b, const Scene& s) {
  uint16_t c = mixColor(s.palette.sunGlow, s.palette.neonAccent, 100);
  thickLine(b, s.focalX, b.h * 35 / 100, s.focalX - b.w / 9, b.h * 76 / 100, max(2, b.w / 120), c);
  thickLine(b, s.focalX, b.h * 45 / 100, s.focalX + b.w / 8, b.h * 80 / 100, max(2, b.w / 120), c);
  fillRect(b, s.focalX - b.w / 20, b.h * 73 / 100, b.w / 10, 3, lighten(c, 30));
  fillRect(b, s.focalX + b.w / 15, b.h * 79 / 100, b.w / 9, 3, c);
}

static void drawSmokePlume(Buffer& b, const Scene& s) {
  int x = s.focalX - b.w / 24;
  int y = b.h * 38 / 100;
  for (int i = 0; i < 4; ++i) {
    int w = b.w / 18 + i * b.w / 40;
    fillRect(b, x - i * 2, y - i * 4, w, 4, mixColor(s.palette.fog, s.palette.cloudBase, 90));
    fillRect(b, x + w / 5 - i * 2, y - i * 4 - 2, w / 2, 2, mixColor(s.palette.cloudHighlight, s.palette.fog, 80));
  }
}

static void drawCaveFrame(Buffer& b, const Scene& s) {
  uint16_t c = darken(s.palette.cliffDark, 90);
  fillRect(b, 0, 0, b.w / 7, b.h, c);
  fillRect(b, b.w * 6 / 7, 0, b.w / 7, b.h, c);
  fillRect(b, 0, 0, b.w, b.h / 7, c);
  fillRect(b, 0, b.h * 88 / 100, b.w, b.h * 12 / 100, c);
  Pt leftSpike[] = {{0, b.h / 7}, {b.w / 9, b.h / 3}, {b.w / 6, b.h / 7}};
  Pt rightSpike[] = {{b.w - 1, b.h / 7}, {b.w * 8 / 9, b.h / 3}, {b.w * 5 / 6, b.h / 7}};
  fillPoly(b, leftSpike, 3, c);
  fillPoly(b, rightSpike, 3, c);
  for (int x = b.w / 4; x < b.w * 4 / 5; x += b.w / 6) {
    Pt stalactite[] = {{x - b.w / 24, b.h / 7}, {x + b.w / 30, b.h / 7}, {x, b.h / 3}};
    fillPoly(b, stalactite, 3, c);
  }
  Pt pool[] = {{b.w / 4, b.h * 72 / 100}, {b.w * 3 / 4, b.h * 70 / 100}, {b.w * 7 / 8, b.h * 88 / 100}, {b.w / 8, b.h * 88 / 100}};
  fillPoly(b, pool, 4, darken(s.palette.water, 20));
  fillRect(b, b.w / 3, b.h * 75 / 100, b.w / 3, 2, s.palette.waterLight);
}

static void drawGlowCrystals(Buffer& b, const Scene& s) {
  uint16_t body = mixColor(s.palette.neonAccent, s.palette.waterLight, 80);
  uint16_t shine = lighten(body, 50);
  for (int i = 0; i < 5; ++i) {
    int x = b.w / 7 + i * b.w / 6;
    int h = b.h / 8 + (i & 1) * b.h / 12;
    int y = b.h * 78 / 100;
    Pt p[] = {{x, y - h}, {x - b.w / 40, y}, {x, y + 3}, {x + b.w / 40, y}};
    fillPoly(b, p, 4, body);
    fillRect(b, x, y - h + 1, 1, h, shine);
  }
}

static void drawFloatingIslands(Buffer& b, const Scene& s) {
  uint16_t top = mixColor(s.palette.cliffLight, s.palette.forestFar, 70);
  uint16_t bottom = s.palette.cliffDark;
  for (int i = 0; i < 3; ++i) {
    int cx = b.w / 5 + i * b.w / 3;
    int cy = b.h / 3 + (i & 1) * b.h / 10;
    int w = b.w / 6 + (i == 1 ? b.w / 8 : 0);
    Pt island[] = {{cx - w / 2, cy}, {cx + w / 2, cy}, {cx + w / 4, cy + b.h / 10}, {cx - w / 5, cy + b.h / 9}};
    fillPoly(b, island, 4, top);
    Pt under[] = {{cx - w / 6, cy + b.h / 9}, {cx + w / 8, cy + b.h / 9}, {cx, cy + b.h / 5}};
    fillPoly(b, under, 3, bottom);
    fillRect(b, cx - w / 4, cy - 4, w / 2, 4, s.palette.forestNear);
    Pt tree[] = {{cx, cy - b.h / 10}, {cx - b.h / 18, cy - 2}, {cx + b.h / 18, cy - 2}};
    fillPoly(b, tree, 3, darken(s.palette.forestNear, 60));
  }
}

static void drawWaterfalls(Buffer& b, const Scene& s) {
  if (hasDetail(s, DETAIL_FLOATING_ISLANDS)) {
    for (int i = 0; i < 2; ++i) {
      int x = b.w / 4 + i * b.w / 4 + b.w / 24;
      fillRect(b, x, b.h / 3 + b.h / 12, 2, b.h / 3, s.palette.waterLight);
      fillRect(b, x - 1, b.h * 76 / 100, 4, 2, lighten(s.palette.waterLight, 40));
    }
    return;
  }
  int x = s.vanishingX - b.w / 24;
  fillRect(b, x, s.vanishingY - b.h / 16, b.w / 12, b.h / 2, s.palette.waterLight);
  fillRect(b, x + b.w / 28, s.vanishingY - b.h / 16, 2, b.h / 2, lighten(s.palette.waterLight, 45));
  fillRect(b, x - 2, b.h * 73 / 100, b.w / 10, 3, mixColor(s.palette.fog, s.palette.waterLight, 80));
}

static void drawRingPlanet(Buffer& b, const Scene& s) {
  int x = b.w * 72 / 100;
  int y = b.h * 22 / 100;
  int r = max(7, b.w / 12);
  fillCircle(b, x, y, r, s.palette.moonCore);
  fillCircle(b, x - r / 3, y - r / 4, max(2, r / 4), mixColor(s.palette.moonGlow, s.palette.skyTop, 80));
  thickLine(b, x - r - b.w / 20, y + 4, x + r + b.w / 20, y - 4, max(1, b.w / 160), s.palette.neonAccent);
  fillCircle(b, b.w / 5, b.h / 4, max(4, b.w / 30), s.palette.moonGlow);
}

static void drawAlienSpires(Buffer& b, const Scene& s) {
  fillRect(b, 0, b.h * 76 / 100, b.w, b.h * 24 / 100, darken(s.palette.cliffDark, 30));
  for (int i = 0; i < 5; ++i) {
    int x = b.w / 10 + i * b.w / 5;
    int h = b.h / 5 + (i % 3) * b.h / 10;
    Pt p[] = {{x, b.h - h}, {x - b.w / 28, b.h - 1}, {x + b.w / 32, b.h - 1}};
    fillPoly(b, p, 3, mixColor(s.palette.rock, s.palette.neonAccent, 55));
    fillRect(b, x - 1, b.h - h + h / 4, 2, h / 2, s.palette.neonAccent);
  }
}

static void drawNeonGrid(Buffer& b, const Scene& s) {
  uint16_t c = mixColor(s.palette.neonAccent, s.palette.waterLight, 90);
  int vy = max(s.skyHeight + b.h / 10, b.h / 2);
  fillCircle(b, s.vanishingX, vy - b.h / 7, max(8, b.w / 9), s.palette.sunGlow);
  fillCircle(b, s.vanishingX, vy - b.h / 7, max(7, b.w / 10), s.palette.sunCore);
  drawRidges(b, s, vy + b.h / 18, b.h / 9, darken(s.palette.mountainDark, 50));
  fillRect(b, 0, vy, b.w, b.h - vy, darken(s.palette.cliffDark, 55));
  for (int i = -4; i <= 4; ++i) {
    int x = s.vanishingX + i * b.w / 12;
    line(b, x, vy, s.vanishingX + i * b.w / 5, b.h - 1, c);
  }
  for (int i = 0; i < 6; ++i) {
    int y = vy + i * i * b.h / 36;
    if (y < b.h) {
      int half = (y - vy) * b.w / max(1, b.h - vy) + b.w / 12;
      hline(b, s.vanishingX - half, s.vanishingX + half, y, c);
    }
  }
}

static void drawSpecialBackdrop(Buffer& b, const Scene& s) {
  switch (s.prior) {
    case PRIOR_NEON_DESERT_ROAD:
      drawDesertMesas(b, s);
      break;
    case PRIOR_AURORA_GLACIER:
      drawSnowPeaks(b, s);
      {
        Pt ice[] = {{0, b.h * 68 / 100}, {b.w - 1, b.h * 66 / 100}, {b.w - 1, b.h - 1}, {0, b.h - 1}};
        fillPoly(b, ice, 4, mixColor(s.palette.water, s.palette.snow, 95));
      }
      break;
    case PRIOR_NEON_VOLCANO_ISLAND:
      fillRect(b, 0, b.h * 70 / 100, b.w, b.h * 30 / 100, darken(s.palette.water, 55));
      break;
    case PRIOR_CRYSTAL_CAVE:
      fillRect(b, 0, b.h / 3, b.w, b.h * 2 / 3, darken(s.palette.cliffDark, 65));
      break;
    case PRIOR_FLOATING_ISLANDS:
      for (int y = b.h / 2; y < b.h; y += b.h / 8) {
        fillRect(b, 0, y, b.w, 3, mixColor(s.palette.cloudBase, s.palette.skyBottom, 130));
      }
      break;
    case PRIOR_WATERFALL_CANYON:
      drawCanyonWalls(b, s);
      {
        Pt pool[] = {{0, b.h * 74 / 100}, {b.w - 1, b.h * 72 / 100}, {b.w - 1, b.h - 1}, {0, b.h - 1}};
        fillPoly(b, pool, 4, s.palette.water);
      }
      break;
    case PRIOR_ALIEN_PLANET:
      drawRidges(b, s, b.h * 68 / 100, b.h / 8, mixColor(s.palette.mountainDark, s.palette.neonAccent, 35));
      break;
    case PRIOR_RETRO_GRID_HORIZON:
      break;
    default:
      break;
  }
}

static void drawDetailTokens(Buffer& b, const Scene& s) {
  Rng rng(s.seed ^ 0xd7a11);
  if (RENDER_DETAIL_SUN && hasDetail(s, DETAIL_SUN)) {
    if (!hasDetail(s, DETAIL_DESERT_ROAD) && !hasDetail(s, DETAIL_NEON_GRID)) {
      int x = rng.range(b.w / 8, b.w * 7 / 8);
      int y = rng.range(b.h / 9, max(b.h / 8, s.skyHeight - b.h / 10));
      int r = max(3, b.w / 28);
      fillCircle(b, x, y, r + 1, s.palette.sunGlow);
      fillCircle(b, x, y, r, s.palette.sunCore);
    }
  }
  if (RENDER_DETAIL_MOON && hasDetail(s, DETAIL_MOON)) {
    if (!hasDetail(s, DETAIL_DESERT_ROAD) && !hasDetail(s, DETAIL_RING_PLANET)) {
      int x = rng.range(b.w / 8, b.w * 7 / 8), y = rng.range(b.h / 10, b.h / 3), r = max(3, b.w / 32);
      fillCircle(b, x, y, r + 1, s.palette.moonGlow);
      fillCircle(b, x, y, r, s.palette.moonCore);
      fillCircle(b, x + r / 2, y - r / 4, r, s.palette.skyTop);
    }
  }
  if (RENDER_DETAIL_STARS && hasDetail(s, DETAIL_STARS)) {
    for (int i = 0; i < max(8, b.w / 8); ++i) setPixel(b, rng.range(0, b.w - 1), rng.range(0, max(1, s.skyHeight - 1)), s.palette.star);
  }
  if (RENDER_DETAIL_CLOUDS && hasDetail(s, DETAIL_CLOUDS)) {
    for (int i = 0; i < rng.range(2, 3); ++i) {
      drawCloudCluster(b, rng.range(-b.w / 10, b.w - b.w / 6), rng.range(b.h / 10, max(b.h / 9, s.skyHeight - b.h / 12)), rng.range(b.w / 8, b.w / 4), s.palette);
    }
  }
  if (RENDER_DETAIL_FOG && hasDetail(s, DETAIL_FOG)) {
    for (int y = max(s.skyHeight, b.h * 48 / 100); y < b.h * 75 / 100; y += max(12, b.h / 7)) {
      int x = rng.range(-b.w / 10, b.w / 4);
      int w = rng.range(b.w / 2, b.w * 4 / 5);
      uint16_t fog = mixColor(s.palette.fog, s.palette.skyBottom, 115);
      fillRect(b, x, y, w, 3, fog);
      fillRect(b, x + w / 5, y - 2, w / 3, 2, mixColor(fog, s.palette.cloudHighlight, 60));
    }
  }
  if (RENDER_DETAIL_SNOW_HIGHLIGHTS && hasDetail(s, DETAIL_SNOW_HIGHLIGHTS)) {
    if (s.main == MAIN_SNOW_PEAKS || s.main == MAIN_JAGGED_MOUNTAINS) {
      int peakY = max(4, s.skyHeight - b.h / 8);
      Pt cap[] = {{s.mainPeakX, peakY}, {s.mainPeakX - b.w / 18, peakY + b.h / 7}, {s.mainPeakX + b.w / 22, peakY + b.h / 8}};
      fillPoly(b, cap, 3, s.palette.snow);
    }
    if (hasFg(s, FG_SNOW_FIELD) || hasFg(s, FG_ICE_LAKE)) {
      int y = hasFg(s, FG_SNOW_FIELD) ? b.h * 76 / 100 : b.h * 72 / 100;
      for (int i = 0; i < 4; ++i) {
        int x = b.w / 8 + i * b.w / 5;
        fillRect(b, x, y + (i & 1) * 4, b.w / 10, 2, mixColor(s.palette.snow, s.palette.waterLight, 65));
      }
    }
  }
  if (RENDER_DETAIL_TREE_TRUNKS && hasDetail(s, DETAIL_TREE_TRUNKS) && (s.main == MAIN_REDWOOD_FOREST || s.main == MAIN_PINE_FOREST || hasMid(s, MID_FOREST_CORRIDOR))) {
    fillRect(b, 0, 0, max(3, b.w / 32), b.h, darken(s.palette.forestNear, 90));
    fillRect(b, b.w - max(4, b.w / 26), 0, max(4, b.w / 26), b.h, darken(s.palette.forestNear, 110));
  }
  if (hasDetail(s, DETAIL_DESERT_ROAD)) drawDesertRoad(b, s);
  if (hasDetail(s, DETAIL_CACTUS)) {
    drawCactus(b, b.w / 8, b.h - 4, b.h / 7, darken(s.palette.forestNear, 75));
    drawCactus(b, b.w * 7 / 8, b.h - 6, b.h / 9, darken(s.palette.forestNear, 75));
  }
  if (hasDetail(s, DETAIL_TELEPHONE_POLES)) drawTelephonePoles(b, s);
  if (hasDetail(s, DETAIL_VOLCANO_CONE)) drawVolcanoCone(b, s);
  if (hasDetail(s, DETAIL_LAVA_CRACKS)) drawLavaCracks(b, s);
  if (hasDetail(s, DETAIL_SMOKE_PLUME)) drawSmokePlume(b, s);
  if (hasDetail(s, DETAIL_CAVE_FRAME)) drawCaveFrame(b, s);
  if (hasDetail(s, DETAIL_GLOW_CRYSTALS)) drawGlowCrystals(b, s);
  if (hasDetail(s, DETAIL_FLOATING_ISLANDS)) drawFloatingIslands(b, s);
  if (hasDetail(s, DETAIL_WATERFALLS)) drawWaterfalls(b, s);
  if (hasDetail(s, DETAIL_RING_PLANET)) drawRingPlanet(b, s);
  if (hasDetail(s, DETAIL_ALIEN_SPIRES)) drawAlienSpires(b, s);
  if (hasDetail(s, DETAIL_NEON_GRID)) drawNeonGrid(b, s);
  drawCityItems(b, s);
  if (RENDER_DETAIL_WAVE_LINES && hasDetail(s, DETAIL_WAVE_LINES) && (hasFg(s, FG_OCEAN_WAVES) || hasFg(s, FG_LAKE) || hasFg(s, FG_ICE_LAKE))) {
    int waterTop = hasFg(s, FG_OCEAN_WAVES) ? b.h * 64 / 100 : b.h * 67 / 100;
    for (int row = 0; row < 3; ++row) {
      int y = waterTop + b.h / 12 + row * b.h / 9;
      for (int x = (row * b.w / 12 + s.seed) % max(8, b.w / 8); x < b.w; x += max(22, b.w / 7)) {
        int w = rng.range(max(4, b.w / 28), max(5, b.w / 12));
        fillRect(b, x, y, w, 2, s.palette.waterLight);
        fillRect(b, x + w / 4, y + 2, max(2, w / 2), 1, mixColor(s.palette.waterLight, s.palette.water, 80));
      }
    }
  }
}

static void addPixelGrain(Buffer& b, Rng& rng, const Palette& p) {
  int grains = b.w * b.h / 260;
  for (int i = 0; i < grains; ++i) {
    int x = rng.range(0, b.w - 1), y = rng.range(0, b.h - 1);
    uint16_t& c = b.pixels[y * b.w + x];
    c = rng.chance(50) ? lighten(c, 10) : darken(c, 10);
  }
  for (int y = 0; y < b.h; ++y) {
    int edge = abs(y - b.h / 2);
    for (int x = 0; x < b.w; ++x) {
      int dx = abs(x - b.w / 2);
      int v = max(0, (dx * 255 / b.w + edge * 255 / b.h) - 155);
      if (v > 0) b.pixels[y * b.w + x] = darken(b.pixels[y * b.w + x], min(45, v));
    }
  }
}

void renderTarget(const Scene& scene, Buffer& buf) {
  if (RENDER_SKY) drawSkyByToken(buf, scene);
  if (isSpecialPrior(scene.prior)) {
    drawSpecialBackdrop(buf, scene);
    drawDetailTokens(buf, scene);
    Rng rng(scene.seed ^ 0x600d);
    if (RENDER_PIXEL_GRAIN) addPixelGrain(buf, rng, scene.palette);
    return;
  }
  drawMainByToken(buf, scene);
  drawMidgroundByTokens(buf, scene);
  drawForegroundByTokens(buf, scene);
  drawDetailTokens(buf, scene);
  Rng rng(scene.seed ^ 0x600d);
  if (RENDER_PIXEL_GRAIN) addPixelGrain(buf, rng, scene.palette);
}

static int clampInt(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

static int approxGaussian(Rng& rng) {
  int sum = 0;
  for (int i = 0; i < 6; ++i) sum += rng.range(0, 255);
  return sum / 6 - 127;
}

void drawDenoiseFrame(const uint16_t* target, uint16_t* out, int w, int h, uint8_t noiseAmount, uint32_t frameSeed) {
  if (noiseAmount == 0) {
    memcpy(out, target, sizeof(uint16_t) * w * h);
    return;
  }
  Rng rng(frameSeed);
  if (noiseAmount == 255) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        int base = clampInt(approxGaussian(rng) + 128, 0, 255);
        int rr = clampInt(base + approxGaussian(rng) / 2, 0, 255) * 31 / 255;
        int gg = clampInt(base + approxGaussian(rng) / 2, 0, 255) * 63 / 255;
        int bb = clampInt(base + approxGaussian(rng) / 2, 0, 255) * 31 / 255;
        out[y * w + x] = pack565(rr, gg, bb);
      }
    }
    return;
  }
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      uint16_t c = target[y * w + x];
      int amp5 = noiseAmount * 31 / 255;
      int amp6 = noiseAmount * 63 / 255;
      int rr = clampInt(r5(c) + approxGaussian(rng) * amp5 / 127, 0, 31);
      int gg = clampInt(g6(c) + approxGaussian(rng) * amp6 / 127, 0, 63);
      int bb = clampInt(b5(c) + approxGaussian(rng) * amp5 / 127, 0, 31);
      out[y * w + x] = pack565(rr, gg, bb);
    }
  }
}
