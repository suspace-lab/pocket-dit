#include "scene.h"
#include "rng.h"

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static const Palette kPalettes[] = {
    {"Aqua Magenta", rgb565(12, 18, 104), rgb565(0, 210, 240), rgb565(255, 232, 74), rgb565(255, 76, 188), rgb565(232, 244, 255), rgb565(180, 210, 255), rgb565(108, 202, 246), rgb565(34, 24, 118), rgb565(238, 252, 255), rgb565(32, 24, 104), rgb565(0, 146, 190), rgb565(0, 214, 226), rgb565(128, 255, 248), rgb565(255, 156, 128), rgb565(172, 84, 210), rgb565(58, 38, 126), rgb565(102, 66, 168), rgb565(170, 232, 246), rgb565(202, 232, 252), rgb565(252, 218, 255), rgb565(246, 252, 255), rgb565(255, 44, 184), rgb565(118, 142, 208)},
    {"Dreamcast Sunset", rgb565(72, 34, 166), rgb565(255, 112, 72), rgb565(255, 226, 62), rgb565(255, 142, 86), rgb565(232, 236, 255), rgb565(190, 198, 250), rgb565(200, 128, 222), rgb565(34, 34, 118), rgb565(238, 246, 255), rgb565(38, 28, 112), rgb565(0, 126, 186), rgb565(0, 104, 228), rgb565(96, 208, 255), rgb565(255, 172, 112), rgb565(210, 84, 164), rgb565(76, 42, 128), rgb565(128, 58, 156), rgb565(224, 146, 204), rgb565(242, 176, 202), rgb565(255, 206, 168), rgb565(255, 248, 190), rgb565(255, 74, 172), rgb565(156, 106, 176)},
    {"Ice Neon", rgb565(16, 42, 196), rgb565(112, 232, 255), rgb565(255, 240, 112), rgb565(120, 255, 206), rgb565(236, 248, 255), rgb565(186, 220, 255), rgb565(148, 226, 255), rgb565(54, 42, 178), rgb565(238, 255, 255), rgb565(22, 42, 120), rgb565(0, 164, 210), rgb565(0, 156, 255), rgb565(150, 255, 250), rgb565(206, 190, 255), rgb565(128, 104, 222), rgb565(52, 58, 148), rgb565(82, 82, 182), rgb565(190, 246, 255), rgb565(210, 244, 255), rgb565(246, 255, 255), rgb565(248, 255, 255), rgb565(72, 255, 168), rgb565(96, 178, 224)},
    {"Bubblegum Coast", rgb565(66, 32, 158), rgb565(244, 106, 190), rgb565(255, 224, 86), rgb565(255, 116, 180), rgb565(236, 232, 255), rgb565(206, 202, 250), rgb565(196, 118, 224), rgb565(50, 34, 126), rgb565(238, 248, 255), rgb565(40, 32, 120), rgb565(0, 142, 198), rgb565(0, 100, 236), rgb565(82, 216, 255), rgb565(255, 182, 142), rgb565(176, 92, 206), rgb565(70, 48, 142), rgb565(124, 70, 176), rgb565(230, 166, 224), rgb565(244, 174, 222), rgb565(255, 218, 238), rgb565(255, 246, 214), rgb565(255, 78, 178), rgb565(158, 112, 206)},
    {"Cyber Redwood", rgb565(8, 36, 108), rgb565(0, 166, 178), rgb565(255, 198, 78), rgb565(255, 92, 184), rgb565(226, 244, 255), rgb565(176, 210, 246), rgb565(82, 172, 210), rgb565(36, 24, 112), rgb565(226, 246, 255), rgb565(56, 24, 116), rgb565(0, 132, 176), rgb565(0, 220, 218), rgb565(112, 255, 244), rgb565(244, 128, 132), rgb565(174, 70, 164), rgb565(52, 42, 118), rgb565(108, 62, 148), rgb565(162, 230, 232), rgb565(168, 236, 238), rgb565(236, 128, 218), rgb565(238, 252, 255), rgb565(255, 62, 190), rgb565(94, 150, 178)},
    {"Aurora Violet", rgb565(4, 8, 44), rgb565(84, 38, 166), rgb565(255, 204, 82), rgb565(255, 86, 190), rgb565(226, 244, 255), rgb565(184, 214, 255), rgb565(104, 130, 224), rgb565(34, 24, 120), rgb565(224, 246, 255), rgb565(34, 24, 104), rgb565(0, 112, 178), rgb565(0, 118, 220), rgb565(82, 238, 244), rgb565(196, 124, 224), rgb565(120, 76, 206), rgb565(42, 34, 106), rgb565(92, 72, 180), rgb565(126, 206, 250), rgb565(100, 222, 244), rgb565(150, 255, 204), rgb565(246, 252, 255), rgb565(255, 68, 212), rgb565(84, 110, 184)},
    {"Candy Glacier", rgb565(36, 72, 206), rgb565(170, 142, 240), rgb565(255, 232, 92), rgb565(255, 118, 188), rgb565(238, 244, 255), rgb565(206, 218, 255), rgb565(255, 178, 222), rgb565(92, 38, 188), rgb565(234, 255, 255), rgb565(40, 34, 126), rgb565(0, 146, 200), rgb565(0, 208, 226), rgb565(126, 255, 246), rgb565(238, 176, 226), rgb565(168, 94, 222), rgb565(58, 50, 146), rgb565(112, 86, 190), rgb565(206, 228, 255), rgb565(222, 222, 255), rgb565(250, 206, 244), rgb565(252, 254, 255), rgb565(78, 246, 226), rgb565(126, 164, 230)},
    {"Laser Canyon", rgb565(26, 24, 112), rgb565(255, 92, 34), rgb565(255, 226, 58), rgb565(255, 88, 156), rgb565(232, 230, 250), rgb565(194, 204, 250), rgb565(232, 88, 158), rgb565(64, 34, 122), rgb565(238, 238, 255), rgb565(50, 34, 114), rgb565(0, 128, 170), rgb565(0, 204, 220), rgb565(120, 255, 238), rgb565(255, 142, 96), rgb565(216, 66, 132), rgb565(92, 42, 104), rgb565(150, 58, 132), rgb565(236, 134, 182), rgb565(248, 150, 134), rgb565(255, 192, 160), rgb565(255, 244, 174), rgb565(255, 58, 164), rgb565(172, 94, 132)},
};

template <typename T, size_t N>
static T pick(Rng& rng, const T (&items)[N]) {
  return items[rng.range(0, static_cast<int>(N) - 1)];
}

template <typename T, size_t N>
static void addUnique(Rng& rng, T* out, int& count, int maxCount, const T (&items)[N]) {
  for (int tries = 0; tries < 12 && count < maxCount; ++tries) {
    T candidate = pick(rng, items);
    bool exists = false;
    for (int i = 0; i < count; ++i) exists |= out[i] == candidate;
    if (!exists) out[count++] = candidate;
  }
}

static bool hasForeground(const Scene& s, ForegroundToken token) {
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

static bool hasWater(const Scene& s) {
  return hasForeground(s, FG_RIVER) || hasForeground(s, FG_CREEK) || hasForeground(s, FG_LAKE) ||
         hasForeground(s, FG_ICE_LAKE) || hasForeground(s, FG_OCEAN_WAVES);
}

static bool hasForest(const Scene& s) {
  return s.main == MAIN_REDWOOD_FOREST || s.main == MAIN_PINE_FOREST || hasMid(s, MID_FOREST_CORRIDOR);
}

static bool hasOcean(const Scene& s) {
  return s.prior == PRIOR_DIAGONAL_COAST || hasForeground(s, FG_OCEAN_WAVES);
}

static bool hasSnow(const Scene& s) {
  return s.main == MAIN_SNOW_PEAKS || hasForeground(s, FG_ICE_LAKE) || hasForeground(s, FG_SNOW_FIELD);
}

static bool isCityPrior(LayoutPrior prior) {
  return prior == PRIOR_NEON_SKYLINE ||
         prior == PRIOR_RIVERSIDE_DOWNTOWN ||
         prior == PRIOR_HARBOR_CITY ||
         prior == PRIOR_HILLSIDE_TOWN ||
         prior == PRIOR_CANAL_CITY;
}

static bool isExpandedSpecialPrior(LayoutPrior prior) {
  return prior == PRIOR_NEON_DESERT_ROAD ||
         prior == PRIOR_AURORA_GLACIER ||
         prior == PRIOR_NEON_VOLCANO_ISLAND ||
         prior == PRIOR_CRYSTAL_CAVE ||
         prior == PRIOR_FLOATING_ISLANDS ||
         prior == PRIOR_WATERFALL_CANYON ||
         prior == PRIOR_ALIEN_PLANET ||
         prior == PRIOR_RETRO_GRID_HORIZON;
}

static DetailToken pickCityItem(Rng& rng, const Scene& s) {
  switch (s.prior) {
    case PRIOR_NEON_SKYLINE: {
      const DetailToken items[] = {DETAIL_CITY_SKYLINE, DETAIL_CITY_TOWER};
      return pick(rng, items);
    }
    case PRIOR_RIVERSIDE_DOWNTOWN: {
      const DetailToken items[] = {DETAIL_CITY_SKYLINE, DETAIL_CITY_BRIDGE, DETAIL_CITY_TOWER};
      return pick(rng, items);
    }
    case PRIOR_HARBOR_CITY: {
      const DetailToken items[] = {DETAIL_CITY_HARBOR_CRANES, DETAIL_CITY_SKYLINE, DETAIL_CITY_BRIDGE};
      return pick(rng, items);
    }
    case PRIOR_HILLSIDE_TOWN: {
      const DetailToken items[] = {DETAIL_CITY_CANAL_BLOCKS, DETAIL_CITY_TOWER, DETAIL_CITY_SKYLINE};
      return pick(rng, items);
    }
    case PRIOR_CANAL_CITY:
    default: {
      const DetailToken items[] = {DETAIL_CITY_CANAL_BLOCKS, DETAIL_CITY_BRIDGE, DETAIL_CITY_SKYLINE};
      return pick(rng, items);
    }
  }
}

static int red8(uint16_t c) { return ((c >> 11) & 31) * 255 / 31; }
static int green8(uint16_t c) { return ((c >> 5) & 63) * 255 / 63; }
static int blue8(uint16_t c) { return (c & 31) * 255 / 31; }

static bool isMuddyYellowGreen(uint16_t c) {
  int r = red8(c);
  int g = green8(c);
  int b = blue8(c);
  return g > 95 && r > 70 && r < 190 && b < 110 && g > b + 30;
}

static bool passesColorGuardrail(const Palette& p) {
  return !isMuddyYellowGreen(p.skyBottom) &&
         !isMuddyYellowGreen(p.mountainLight) &&
         !isMuddyYellowGreen(p.forestNear) &&
         !isMuddyYellowGreen(p.forestFar) &&
         !isMuddyYellowGreen(p.beach) &&
         !isMuddyYellowGreen(p.cliffLight) &&
         !isMuddyYellowGreen(p.cliffDark) &&
         !isMuddyYellowGreen(p.rock);
}

template <size_t N>
static Palette pickGuardedPalette(Rng& rng, const int (&ids)[N]) {
  int start = rng.range(0, static_cast<int>(N) - 1);
  for (size_t i = 0; i < N; ++i) {
    const Palette& p = kPalettes[ids[(start + i) % N]];
    if (passesColorGuardrail(p)) return p;
  }
  return kPalettes[0];
}

static Palette pickPalette(Rng& rng, const Scene& s) {
  switch (s.prior) {
    case PRIOR_ALPINE_PEAKS: {
      const int ids[] = {0, 1, 6};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_FOREST_CORRIDOR: {
      const int ids[] = {0, 4, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_DIAGONAL_COAST: {
      const int ids[] = {1, 3, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_CANYON_VALLEY: {
      const int ids[] = {1, 7, 3};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_LAKE_BASIN:
    case PRIOR_AURORA_ICEFIELD: {
      const int ids[] = {0, 2, 5, 6};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_MESA_MONUMENT:
    case PRIOR_DUNE_RUINS: {
      const int ids[] = {1, 7, 3};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_ISLAND_LAGOON: {
      const int ids[] = {0, 3, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_NIGHT_CITY_COAST: {
      const int ids[] = {3, 5, 1};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_GLACIER_FJORD:
    case PRIOR_SALT_FLATS:
    case PRIOR_TEMPLE_LAKE: {
      const int ids[] = {2, 6, 0};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_REDWOOD_OVERLOOK:
    case PRIOR_STEPPE_RIVER: {
      const int ids[] = {4, 0, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_VOLCANIC_COAST:
    case PRIOR_BLACK_SAND_BAY: {
      const int ids[] = {5, 3, 1};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_MOONLIT_RUINS:
    case PRIOR_CLIFFSIDE_CITADEL: {
      const int ids[] = {5, 1, 6};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_NEON_SKYLINE:
    case PRIOR_RIVERSIDE_DOWNTOWN:
    case PRIOR_HARBOR_CITY:
    case PRIOR_HILLSIDE_TOWN:
    case PRIOR_CANAL_CITY: {
      const int ids[] = {0, 1, 3, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_NEON_DESERT_ROAD:
    case PRIOR_NEON_VOLCANO_ISLAND:
    case PRIOR_ALIEN_PLANET:
    case PRIOR_RETRO_GRID_HORIZON: {
      const int ids[] = {1, 5, 7, 3};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_AURORA_GLACIER:
    case PRIOR_FLOATING_ISLANDS: {
      const int ids[] = {2, 5, 6, 0};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_CRYSTAL_CAVE: {
      const int ids[] = {0, 2, 5};
      return pickGuardedPalette(rng, ids);
    }
    case PRIOR_WATERFALL_CANYON: {
      const int ids[] = {0, 5, 7};
      return pickGuardedPalette(rng, ids);
    }
    default: {
      const int ids[] = {0, 2, 5, 6};
      return pickGuardedPalette(rng, ids);
    }
  }
}

static void chooseDetails(Rng& rng, Scene& s) {
  DetailToken base[24];
  int n = 0;
  if (s.sky == SKY_NIGHT || s.sky == SKY_AURORA) {
    base[n++] = DETAIL_MOON;
    base[n++] = DETAIL_STARS;
  } else {
    base[n++] = DETAIL_SUN;
    base[n++] = DETAIL_CLOUDS;
  }
  if (s.sky == SKY_FOGGY || s.prior == PRIOR_FOREST_CORRIDOR || hasMid(s, MID_MIST_BANDS)) base[n++] = DETAIL_FOG;
  if (hasSnow(s)) base[n++] = DETAIL_SNOW_HIGHLIGHTS;
  if (hasForest(s)) {
    base[n++] = DETAIL_TREE_TRUNKS;
  }
  if (hasOcean(s)) base[n++] = DETAIL_WAVE_LINES;
  DetailToken forcedCityPrimary = DETAIL_PIXEL_GRAIN;
  DetailToken forcedCitySecondary = DETAIL_PIXEL_GRAIN;
  if (isCityPrior(s.prior)) {
    forcedCityPrimary = pickCityItem(rng, s);
    forcedCitySecondary = (forcedCityPrimary == DETAIL_CITY_SKYLINE) ? DETAIL_CITY_BRIDGE : DETAIL_CITY_SKYLINE;
    base[n++] = forcedCityPrimary;
    base[n++] = forcedCitySecondary;
  }
  switch (s.prior) {
    case PRIOR_NEON_DESERT_ROAD:
      base[n++] = DETAIL_DESERT_ROAD;
      base[n++] = DETAIL_CACTUS;
      base[n++] = DETAIL_TELEPHONE_POLES;
      if (s.sky == SKY_NIGHT) base[n++] = DETAIL_MOON;
      else base[n++] = DETAIL_SUN;
      break;
    case PRIOR_AURORA_GLACIER:
      break;
    case PRIOR_NEON_VOLCANO_ISLAND:
      base[n++] = DETAIL_VOLCANO_CONE;
      base[n++] = DETAIL_LAVA_CRACKS;
      base[n++] = DETAIL_SMOKE_PLUME;
      break;
    case PRIOR_CRYSTAL_CAVE:
      base[n++] = DETAIL_CAVE_FRAME;
      base[n++] = DETAIL_GLOW_CRYSTALS;
      break;
    case PRIOR_FLOATING_ISLANDS:
      base[n++] = DETAIL_FLOATING_ISLANDS;
      base[n++] = DETAIL_WATERFALLS;
      break;
    case PRIOR_WATERFALL_CANYON:
      base[n++] = DETAIL_WATERFALLS;
      break;
    case PRIOR_ALIEN_PLANET:
      base[n++] = DETAIL_RING_PLANET;
      base[n++] = DETAIL_ALIEN_SPIRES;
      break;
    case PRIOR_RETRO_GRID_HORIZON:
      base[n++] = DETAIL_NEON_GRID;
      break;
    default:
      break;
  }
  base[n++] = DETAIL_PIXEL_GRAIN;

  s.detailCount = 0;
  int target = isExpandedSpecialPrior(s.prior) ? 4 : (isCityPrior(s.prior) ? 3 : rng.range(2, 3));
  if (isCityPrior(s.prior)) {
    s.details[s.detailCount++] = forcedCityPrimary;
    if (forcedCitySecondary != forcedCityPrimary) s.details[s.detailCount++] = forcedCitySecondary;
  }
  if (isExpandedSpecialPrior(s.prior)) {
    switch (s.prior) {
      case PRIOR_NEON_DESERT_ROAD:
        s.details[s.detailCount++] = DETAIL_DESERT_ROAD;
        s.details[s.detailCount++] = DETAIL_CACTUS;
        s.details[s.detailCount++] = DETAIL_TELEPHONE_POLES;
        break;
      case PRIOR_AURORA_GLACIER:
        break;
      case PRIOR_NEON_VOLCANO_ISLAND:
        s.details[s.detailCount++] = DETAIL_VOLCANO_CONE;
        s.details[s.detailCount++] = DETAIL_LAVA_CRACKS;
        s.details[s.detailCount++] = DETAIL_SMOKE_PLUME;
        break;
      case PRIOR_CRYSTAL_CAVE:
        s.details[s.detailCount++] = DETAIL_CAVE_FRAME;
        s.details[s.detailCount++] = DETAIL_GLOW_CRYSTALS;
        break;
      case PRIOR_FLOATING_ISLANDS:
        s.details[s.detailCount++] = DETAIL_FLOATING_ISLANDS;
        s.details[s.detailCount++] = DETAIL_WATERFALLS;
        break;
      case PRIOR_WATERFALL_CANYON:
        s.details[s.detailCount++] = DETAIL_WATERFALLS;
        break;
      case PRIOR_ALIEN_PLANET:
        s.details[s.detailCount++] = DETAIL_RING_PLANET;
        s.details[s.detailCount++] = DETAIL_ALIEN_SPIRES;
        break;
      case PRIOR_RETRO_GRID_HORIZON:
        s.details[s.detailCount++] = DETAIL_NEON_GRID;
        break;
      default:
        break;
    }
  }
  for (int tries = 0; tries < 24 && s.detailCount < target; ++tries) {
    DetailToken candidate = base[rng.range(0, n - 1)];
    bool exists = false;
    for (int i = 0; i < s.detailCount; ++i) exists |= s.details[i] == candidate;
    if (!exists) s.details[s.detailCount++] = candidate;
  }

  bool hasCityItem = false;
  for (int i = 0; i < s.detailCount; ++i) {
    bool isCityItem = s.details[i] == DETAIL_CITY_SKYLINE ||
                      s.details[i] == DETAIL_CITY_BRIDGE ||
                      s.details[i] == DETAIL_CITY_TOWER ||
                      s.details[i] == DETAIL_CITY_HARBOR_CRANES ||
                      s.details[i] == DETAIL_CITY_CANAL_BLOCKS;
    if (isCityItem && hasCityItem) s.details[i] = DETAIL_PIXEL_GRAIN;
    hasCityItem |= isCityItem;
  }
}

Scene buildScene(uint32_t seed) {
  Rng rng(seed);
  Scene s{};
  s.seed = seed;
  s.prior = static_cast<LayoutPrior>(rng.range(0, 32));
  s.focalX = rng.range(INTERNAL_W * 35 / 100, INTERNAL_W * 65 / 100);
  s.vanishingX = rng.range(INTERNAL_W * 35 / 100, INTERNAL_W * 65 / 100);
  s.vanishingY = rng.range(INTERNAL_H * 40 / 100, INTERNAL_H * 63 / 100);
  s.skyHeight = rng.range(INTERNAL_H * 36 / 100, INTERNAL_H * 56 / 100);
  s.diagonalDirection = rng.chance(50) ? 1 : -1;
  s.mainPeakX = rng.range(INTERNAL_W * 30 / 100, INTERNAL_W * 70 / 100);
  s.peakCount = rng.range(3, 6);
  s.treeDensity = rng.range(45, 82);
  s.fogLevel = rng.range(18, 62);
  s.waterMouthX = rng.range(INTERNAL_W * 30 / 100, INTERNAL_W * 70 / 100);

  switch (s.prior) {
    case PRIOR_ALPINE_PEAKS: {
      const SkyToken skies[] = {SKY_CLEAR, SKY_DAWN, SKY_SUNSET, SKY_NIGHT, SKY_AURORA, SKY_STORMY};
      const MainToken mains[] = {MAIN_SNOW_PEAKS, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_ROCKY_SLOPE, MID_V_VALLEY};
      const ForegroundToken fgs[] = {FG_ICE_LAKE, FG_SNOW_FIELD, FG_ROCKS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_FOREST_CORRIDOR: {
      const SkyToken skies[] = {SKY_FOGGY, SKY_DAWN, SKY_CLEAR, SKY_NIGHT, SKY_STORMY};
      const MainToken mains[] = {MAIN_REDWOOD_FOREST, MAIN_PINE_FOREST};
      const MidToken mids[] = {MID_FOREST_CORRIDOR, MID_CREEK_PATH, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_CREEK, FG_TREE_ROOTS, FG_FALLEN_LOGS, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_FOREST_CORRIDOR;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_DIAGONAL_COAST: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_FOGGY, SKY_CLEAR, SKY_STORMY, SKY_NIGHT};
      const MainToken mains[] = {MAIN_COASTAL_CLIFFS, MAIN_SEA_STACKS};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_BEACH_STRIP, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_BEACH, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_CANYON_VALLEY: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_CLEAR, SKY_DAWN, SKY_STORMY, SKY_FOGGY};
      const MainToken mains[] = {MAIN_CANYON_WALLS, MAIN_DESERT_MESAS, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_V_VALLEY, MID_CREEK_PATH, MID_ROCKY_SLOPE, MID_WINDING_RIVER};
      const ForegroundToken fgs[] = {FG_CREEK, FG_RIVER, FG_ROCKS, FG_GRASS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_V_VALLEY;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_LAKE_BASIN:
    {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_NIGHT, SKY_AURORA, SKY_FOGGY};
      const MainToken mains[] = {MAIN_SNOW_PEAKS, MAIN_PINE_FOREST, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ICE_LAKE, FG_ROCKS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_AURORA_ICEFIELD: {
      const SkyToken skies[] = {SKY_AURORA, SKY_NIGHT, SKY_FOGGY};
      const MainToken mains[] = {MAIN_SNOW_PEAKS, MAIN_JAGGED_MOUNTAINS, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_ICE_LAKE, FG_SNOW_FIELD, FG_ROCKS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_MESA_MONUMENT: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_DAWN, SKY_CLEAR, SKY_STORMY};
      const MainToken mains[] = {MAIN_DESERT_MESAS, MAIN_CANYON_WALLS};
      const MidToken mids[] = {MID_ROCKY_SLOPE, MID_V_VALLEY, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_GRASS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_ISLAND_LAGOON: {
      const SkyToken skies[] = {SKY_CLEAR, SKY_DAWN, SKY_SUNSET, SKY_FOGGY};
      const MainToken mains[] = {MAIN_SEA_STACKS, MAIN_COASTAL_CLIFFS, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_BEACH_STRIP, MID_LAKE_BASIN, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_BEACH, FG_LAKE, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_NIGHT_CITY_COAST: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_AURORA, SKY_SUNSET};
      const MainToken mains[] = {MAIN_COASTAL_CLIFFS, MAIN_SEA_STACKS, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_BEACH_STRIP, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_BEACH, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_DUNE_RUINS: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_DAWN, SKY_CLEAR, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DESERT_MESAS, MAIN_DISTANT_RIDGES, MAIN_CANYON_WALLS};
      const MidToken mids[] = {MID_ROCKY_SLOPE, MID_MIST_BANDS, MID_V_VALLEY};
      const ForegroundToken fgs[] = {FG_BEACH, FG_ROCKS, FG_GRASS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_GLACIER_FJORD: {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_AURORA, SKY_FOGGY};
      const MainToken mains[] = {MAIN_SNOW_PEAKS, MAIN_DISTANT_RIDGES, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_WINDING_RIVER, MID_MIST_BANDS, MID_V_VALLEY};
      const ForegroundToken fgs[] = {FG_ICE_LAKE, FG_RIVER, FG_ROCKS, FG_SNOW_FIELD};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_WINDING_RIVER;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_REDWOOD_OVERLOOK: {
      const SkyToken skies[] = {SKY_DAWN, SKY_FOGGY, SKY_CLEAR, SKY_SUNSET};
      const MainToken mains[] = {MAIN_REDWOOD_FOREST, MAIN_PINE_FOREST, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_FOREST_CORRIDOR, MID_ROCKY_SLOPE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_TREE_ROOTS, FG_FALLEN_LOGS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_VOLCANIC_COAST: {
      const SkyToken skies[] = {SKY_STORMY, SKY_SUNSET, SKY_NIGHT};
      const MainToken mains[] = {MAIN_JAGGED_MOUNTAINS, MAIN_COASTAL_CLIFFS, MAIN_SEA_STACKS};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_ROCKY_SLOPE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_ROCKS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_MOONLIT_RUINS: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_AURORA, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_CANYON_WALLS, MAIN_PINE_FOREST};
      const MidToken mids[] = {MID_ROCKY_SLOPE, MID_MIST_BANDS, MID_LAKE_BASIN};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_LAKE, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_HIGHLAND_PASS: {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_FOGGY, SKY_STORMY};
      const MainToken mains[] = {MAIN_JAGGED_MOUNTAINS, MAIN_DISTANT_RIDGES, MAIN_SNOW_PEAKS};
      const MidToken mids[] = {MID_V_VALLEY, MID_CREEK_PATH, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_RIVER, FG_ROCKS, FG_GRASS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_V_VALLEY;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_SALT_FLATS: {
      const SkyToken skies[] = {SKY_DAWN, SKY_SUNSET, SKY_CLEAR};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_DESERT_MESAS, MAIN_SNOW_PEAKS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ICE_LAKE, FG_BEACH, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_TEMPLE_LAKE: {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_FOGGY, SKY_NIGHT};
      const MainToken mains[] = {MAIN_PINE_FOREST, MAIN_DISTANT_RIDGES, MAIN_SNOW_PEAKS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_FOREST_CORRIDOR};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ROCKS, FG_PINE_SILHOUETTES, FG_TREE_ROOTS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_CLIFFSIDE_CITADEL: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT, SKY_CLEAR, SKY_STORMY};
      const MainToken mains[] = {MAIN_COASTAL_CLIFFS, MAIN_CANYON_WALLS, MAIN_SEA_STACKS};
      const MidToken mids[] = {MID_ROCKY_SLOPE, MID_DIAGONAL_COASTLINE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_BEACH, FG_OCEAN_WAVES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_BLACK_SAND_BAY: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_STORMY, SKY_SUNSET, SKY_FOGGY};
      const MainToken mains[] = {MAIN_SEA_STACKS, MAIN_COASTAL_CLIFFS, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_MIST_BANDS, MID_BEACH_STRIP};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_ROCKS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_STEPPE_RIVER: {
      const SkyToken skies[] = {SKY_CLEAR, SKY_DAWN, SKY_SUNSET, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_PINE_FOREST, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_WINDING_RIVER, MID_CREEK_PATH, MID_MIST_BANDS, MID_V_VALLEY};
      const ForegroundToken fgs[] = {FG_RIVER, FG_GRASS, FG_ROCKS, FG_PINE_SILHOUETTES};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_WINDING_RIVER;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_NEON_SKYLINE: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_SUNSET, SKY_AURORA};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_COASTAL_CLIFFS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_DIAGONAL_COASTLINE};
      const ForegroundToken fgs[] = {FG_LAKE, FG_OCEAN_WAVES, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_RIVERSIDE_DOWNTOWN: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT, SKY_CLEAR, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_PINE_FOREST};
      const MidToken mids[] = {MID_WINDING_RIVER, MID_LAKE_BASIN, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_RIVER, FG_ROCKS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_WINDING_RIVER;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_HARBOR_CITY: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT, SKY_FOGGY, SKY_STORMY};
      const MainToken mains[] = {MAIN_COASTAL_CLIFFS, MAIN_SEA_STACKS};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_BEACH_STRIP, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_BEACH, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_HILLSIDE_TOWN: {
      const SkyToken skies[] = {SKY_DAWN, SKY_SUNSET, SKY_FOGGY, SKY_CLEAR};
      const MainToken mains[] = {MAIN_PINE_FOREST, MAIN_DISTANT_RIDGES, MAIN_CANYON_WALLS};
      const MidToken mids[] = {MID_ROCKY_SLOPE, MID_FOREST_CORRIDOR, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_PINE_SILHOUETTES, FG_GRASS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_ROCKY_SLOPE;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_CANAL_CITY: {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_NIGHT, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_PINE_FOREST, MAIN_COASTAL_CLIFFS};
      const MidToken mids[] = {MID_CREEK_PATH, MID_LAKE_BASIN, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_CREEK, FG_LAKE, FG_ROCKS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_CREEK_PATH;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 3), fgs);
      break;
    }
    case PRIOR_NEON_DESERT_ROAD: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT, SKY_DAWN};
      const MainToken mains[] = {MAIN_DESERT_MESAS, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_V_VALLEY, MID_ROCKY_SLOPE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS, FG_BEACH, FG_GRASS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_V_VALLEY;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 2), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_AURORA_GLACIER: {
      const SkyToken skies[] = {SKY_AURORA, SKY_NIGHT};
      const MainToken mains[] = {MAIN_SNOW_PEAKS, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_V_VALLEY};
      const ForegroundToken fgs[] = {FG_ICE_LAKE, FG_SNOW_FIELD, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_NEON_VOLCANO_ISLAND: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT, SKY_STORMY};
      const MainToken mains[] = {MAIN_SEA_STACKS, MAIN_COASTAL_CLIFFS, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_DIAGONAL_COASTLINE, MID_ROCKY_SLOPE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_OCEAN_WAVES, FG_ROCKS, FG_BEACH};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_DIAGONAL_COASTLINE;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(2, 3), fgs);
      break;
    }
    case PRIOR_CRYSTAL_CAVE: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_AURORA};
      const MainToken mains[] = {MAIN_CANYON_WALLS, MAIN_DISTANT_RIDGES};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_ROCKY_SLOPE, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ICE_LAKE, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 2), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_FLOATING_ISLANDS: {
      const SkyToken skies[] = {SKY_CLEAR, SKY_AURORA, SKY_NIGHT, SKY_DAWN};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_SNOW_PEAKS};
      const MidToken mids[] = {MID_MIST_BANDS, MID_V_VALLEY, MID_LAKE_BASIN};
      const ForegroundToken fgs[] = {FG_PINE_SILHOUETTES, FG_ROCKS, FG_LAKE};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_MIST_BANDS;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 2), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_WATERFALL_CANYON: {
      const SkyToken skies[] = {SKY_CLEAR, SKY_DAWN, SKY_FOGGY, SKY_SUNSET};
      const MainToken mains[] = {MAIN_CANYON_WALLS, MAIN_DESERT_MESAS};
      const MidToken mids[] = {MID_V_VALLEY, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ROCKS, FG_RIVER};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_V_VALLEY;
      addUnique(rng, s.mids, s.midCount, rng.range(2, 3), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_ALIEN_PLANET: {
      const SkyToken skies[] = {SKY_NIGHT, SKY_AURORA, SKY_STORMY};
      const MainToken mains[] = {MAIN_JAGGED_MOUNTAINS, MAIN_DISTANT_RIDGES, MAIN_CANYON_WALLS};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS, MID_ROCKY_SLOPE};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ROCKS, FG_GRASS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 2), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
    case PRIOR_RETRO_GRID_HORIZON: {
      const SkyToken skies[] = {SKY_SUNSET, SKY_NIGHT};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_JAGGED_MOUNTAINS};
      const MidToken mids[] = {MID_V_VALLEY, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_V_VALLEY;
      addUnique(rng, s.mids, s.midCount, 1, mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, 1, fgs);
      break;
    }
    default: {
      const SkyToken skies[] = {SKY_DAWN, SKY_CLEAR, SKY_FOGGY};
      const MainToken mains[] = {MAIN_DISTANT_RIDGES, MAIN_PINE_FOREST};
      const MidToken mids[] = {MID_LAKE_BASIN, MID_MIST_BANDS};
      const ForegroundToken fgs[] = {FG_LAKE, FG_ROCKS};
      s.sky = pick(rng, skies);
      s.main = pick(rng, mains);
      s.mids[s.midCount++] = MID_LAKE_BASIN;
      addUnique(rng, s.mids, s.midCount, rng.range(1, 2), mids);
      addUnique(rng, s.foregrounds, s.foregroundCount, rng.range(1, 2), fgs);
      break;
    }
  }

  s.palette = pickPalette(rng, s);
  chooseDetails(rng, s);
  return s;
}

#define CASE_NAME(v) case v: return #v

const char* layoutName(LayoutPrior value) {
  switch (value) {
    CASE_NAME(PRIOR_ALPINE_PEAKS);
    CASE_NAME(PRIOR_FOREST_CORRIDOR);
    CASE_NAME(PRIOR_DIAGONAL_COAST);
    CASE_NAME(PRIOR_CANYON_VALLEY);
    CASE_NAME(PRIOR_LAKE_BASIN);
    CASE_NAME(PRIOR_AURORA_ICEFIELD);
    CASE_NAME(PRIOR_MESA_MONUMENT);
    CASE_NAME(PRIOR_ISLAND_LAGOON);
    CASE_NAME(PRIOR_NIGHT_CITY_COAST);
    CASE_NAME(PRIOR_DUNE_RUINS);
    CASE_NAME(PRIOR_GLACIER_FJORD);
    CASE_NAME(PRIOR_REDWOOD_OVERLOOK);
    CASE_NAME(PRIOR_VOLCANIC_COAST);
    CASE_NAME(PRIOR_MOONLIT_RUINS);
    CASE_NAME(PRIOR_HIGHLAND_PASS);
    CASE_NAME(PRIOR_SALT_FLATS);
    CASE_NAME(PRIOR_TEMPLE_LAKE);
    CASE_NAME(PRIOR_CLIFFSIDE_CITADEL);
    CASE_NAME(PRIOR_BLACK_SAND_BAY);
    CASE_NAME(PRIOR_STEPPE_RIVER);
    CASE_NAME(PRIOR_NEON_SKYLINE);
    CASE_NAME(PRIOR_RIVERSIDE_DOWNTOWN);
    CASE_NAME(PRIOR_HARBOR_CITY);
    CASE_NAME(PRIOR_HILLSIDE_TOWN);
    CASE_NAME(PRIOR_CANAL_CITY);
    CASE_NAME(PRIOR_NEON_DESERT_ROAD);
    CASE_NAME(PRIOR_AURORA_GLACIER);
    CASE_NAME(PRIOR_NEON_VOLCANO_ISLAND);
    CASE_NAME(PRIOR_CRYSTAL_CAVE);
    CASE_NAME(PRIOR_FLOATING_ISLANDS);
    CASE_NAME(PRIOR_WATERFALL_CANYON);
    CASE_NAME(PRIOR_ALIEN_PLANET);
    CASE_NAME(PRIOR_RETRO_GRID_HORIZON);
  }
  return "?";
}

const char* skyName(SkyToken value) {
  switch (value) {
    CASE_NAME(SKY_CLEAR);
    CASE_NAME(SKY_SUNSET);
    CASE_NAME(SKY_DAWN);
    CASE_NAME(SKY_NIGHT);
    CASE_NAME(SKY_FOGGY);
    CASE_NAME(SKY_STORMY);
    CASE_NAME(SKY_AURORA);
  }
  return "?";
}

const char* mainName(MainToken value) {
  switch (value) {
    CASE_NAME(MAIN_SNOW_PEAKS);
    CASE_NAME(MAIN_JAGGED_MOUNTAINS);
    CASE_NAME(MAIN_DISTANT_RIDGES);
    CASE_NAME(MAIN_CANYON_WALLS);
    CASE_NAME(MAIN_REDWOOD_FOREST);
    CASE_NAME(MAIN_PINE_FOREST);
    CASE_NAME(MAIN_COASTAL_CLIFFS);
    CASE_NAME(MAIN_SEA_STACKS);
    CASE_NAME(MAIN_DESERT_MESAS);
  }
  return "?";
}

const char* midName(MidToken value) {
  switch (value) {
    CASE_NAME(MID_V_VALLEY);
    CASE_NAME(MID_FOREST_CORRIDOR);
    CASE_NAME(MID_DIAGONAL_COASTLINE);
    CASE_NAME(MID_LAKE_BASIN);
    CASE_NAME(MID_WINDING_RIVER);
    CASE_NAME(MID_CREEK_PATH);
    CASE_NAME(MID_BEACH_STRIP);
    CASE_NAME(MID_MIST_BANDS);
    CASE_NAME(MID_ROCKY_SLOPE);
  }
  return "?";
}

const char* foregroundName(ForegroundToken value) {
  switch (value) {
    CASE_NAME(FG_RIVER);
    CASE_NAME(FG_CREEK);
    CASE_NAME(FG_LAKE);
    CASE_NAME(FG_ICE_LAKE);
    CASE_NAME(FG_OCEAN_WAVES);
    CASE_NAME(FG_BEACH);
    CASE_NAME(FG_ROCKS);
    CASE_NAME(FG_GRASS);
    CASE_NAME(FG_SNOW_FIELD);
    CASE_NAME(FG_TREE_ROOTS);
    CASE_NAME(FG_FALLEN_LOGS);
    CASE_NAME(FG_PINE_SILHOUETTES);
  }
  return "?";
}

const char* detailName(DetailToken value) {
  switch (value) {
    CASE_NAME(DETAIL_SUN);
    CASE_NAME(DETAIL_MOON);
    CASE_NAME(DETAIL_STARS);
    CASE_NAME(DETAIL_CLOUDS);
    CASE_NAME(DETAIL_FOG);
    CASE_NAME(DETAIL_SNOW_HIGHLIGHTS);
    CASE_NAME(DETAIL_TREE_TRUNKS);
    CASE_NAME(DETAIL_WAVE_LINES);
    CASE_NAME(DETAIL_CITY_SKYLINE);
    CASE_NAME(DETAIL_CITY_BRIDGE);
    CASE_NAME(DETAIL_CITY_TOWER);
    CASE_NAME(DETAIL_CITY_HARBOR_CRANES);
    CASE_NAME(DETAIL_CITY_CANAL_BLOCKS);
    CASE_NAME(DETAIL_DESERT_ROAD);
    CASE_NAME(DETAIL_CACTUS);
    CASE_NAME(DETAIL_TELEPHONE_POLES);
    CASE_NAME(DETAIL_VOLCANO_CONE);
    CASE_NAME(DETAIL_LAVA_CRACKS);
    CASE_NAME(DETAIL_SMOKE_PLUME);
    CASE_NAME(DETAIL_CAVE_FRAME);
    CASE_NAME(DETAIL_GLOW_CRYSTALS);
    CASE_NAME(DETAIL_FLOATING_ISLANDS);
    CASE_NAME(DETAIL_WATERFALLS);
    CASE_NAME(DETAIL_RING_PLANET);
    CASE_NAME(DETAIL_ALIEN_SPIRES);
    CASE_NAME(DETAIL_NEON_GRID);
    CASE_NAME(DETAIL_PIXEL_GRAIN);
  }
  return "?";
}
