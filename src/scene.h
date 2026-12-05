#pragma once

#include <Arduino.h>
#include "config.h"

enum LayoutPrior {
  PRIOR_ALPINE_PEAKS,
  PRIOR_FOREST_CORRIDOR,
  PRIOR_DIAGONAL_COAST,
  PRIOR_CANYON_VALLEY,
  PRIOR_LAKE_BASIN,
  PRIOR_AURORA_ICEFIELD,
  PRIOR_MESA_MONUMENT,
  PRIOR_ISLAND_LAGOON,
  PRIOR_NIGHT_CITY_COAST,
  PRIOR_DUNE_RUINS,
  PRIOR_GLACIER_FJORD,
  PRIOR_REDWOOD_OVERLOOK,
  PRIOR_VOLCANIC_COAST,
  PRIOR_MOONLIT_RUINS,
  PRIOR_HIGHLAND_PASS,
  PRIOR_SALT_FLATS,
  PRIOR_TEMPLE_LAKE,
  PRIOR_CLIFFSIDE_CITADEL,
  PRIOR_BLACK_SAND_BAY,
  PRIOR_STEPPE_RIVER,
  PRIOR_NEON_SKYLINE,
  PRIOR_RIVERSIDE_DOWNTOWN,
  PRIOR_HARBOR_CITY,
  PRIOR_HILLSIDE_TOWN,
  PRIOR_CANAL_CITY,
  PRIOR_NEON_DESERT_ROAD,
  PRIOR_AURORA_GLACIER,
  PRIOR_NEON_VOLCANO_ISLAND,
  PRIOR_CRYSTAL_CAVE,
  PRIOR_FLOATING_ISLANDS,
  PRIOR_WATERFALL_CANYON,
  PRIOR_ALIEN_PLANET,
  PRIOR_RETRO_GRID_HORIZON
};

enum SkyToken {
  SKY_CLEAR,
  SKY_SUNSET,
  SKY_DAWN,
  SKY_NIGHT,
  SKY_FOGGY,
  SKY_STORMY,
  SKY_AURORA
};

enum MainToken {
  MAIN_SNOW_PEAKS,
  MAIN_JAGGED_MOUNTAINS,
  MAIN_DISTANT_RIDGES,
  MAIN_CANYON_WALLS,
  MAIN_REDWOOD_FOREST,
  MAIN_PINE_FOREST,
  MAIN_COASTAL_CLIFFS,
  MAIN_SEA_STACKS,
  MAIN_DESERT_MESAS
};

enum MidToken {
  MID_V_VALLEY,
  MID_FOREST_CORRIDOR,
  MID_DIAGONAL_COASTLINE,
  MID_LAKE_BASIN,
  MID_WINDING_RIVER,
  MID_CREEK_PATH,
  MID_BEACH_STRIP,
  MID_MIST_BANDS,
  MID_ROCKY_SLOPE
};

enum ForegroundToken {
  FG_RIVER,
  FG_CREEK,
  FG_LAKE,
  FG_ICE_LAKE,
  FG_OCEAN_WAVES,
  FG_BEACH,
  FG_ROCKS,
  FG_GRASS,
  FG_SNOW_FIELD,
  FG_TREE_ROOTS,
  FG_FALLEN_LOGS,
  FG_PINE_SILHOUETTES
};

enum DetailToken {
  DETAIL_SUN,
  DETAIL_MOON,
  DETAIL_STARS,
  DETAIL_CLOUDS,
  DETAIL_FOG,
  DETAIL_SNOW_HIGHLIGHTS,
  DETAIL_TREE_TRUNKS,
  DETAIL_WAVE_LINES,
  DETAIL_CITY_SKYLINE,
  DETAIL_CITY_BRIDGE,
  DETAIL_CITY_TOWER,
  DETAIL_CITY_HARBOR_CRANES,
  DETAIL_CITY_CANAL_BLOCKS,
  DETAIL_DESERT_ROAD,
  DETAIL_CACTUS,
  DETAIL_TELEPHONE_POLES,
  DETAIL_VOLCANO_CONE,
  DETAIL_LAVA_CRACKS,
  DETAIL_SMOKE_PLUME,
  DETAIL_CAVE_FRAME,
  DETAIL_GLOW_CRYSTALS,
  DETAIL_FLOATING_ISLANDS,
  DETAIL_WATERFALLS,
  DETAIL_RING_PLANET,
  DETAIL_ALIEN_SPIRES,
  DETAIL_NEON_GRID,
  DETAIL_PIXEL_GRAIN
};

struct Palette {
  const char* name;
  uint16_t skyTop;
  uint16_t skyBottom;
  uint16_t sunCore;
  uint16_t sunGlow;
  uint16_t moonCore;
  uint16_t moonGlow;
  uint16_t mountainLight;
  uint16_t mountainDark;
  uint16_t snow;
  uint16_t forestNear;
  uint16_t forestFar;
  uint16_t water;
  uint16_t waterLight;
  uint16_t beach;
  uint16_t cliffLight;
  uint16_t cliffDark;
  uint16_t rock;
  uint16_t fog;
  uint16_t cloudBase;
  uint16_t cloudHighlight;
  uint16_t star;
  uint16_t neonAccent;
  uint16_t grain;
};

struct Scene {
  uint32_t seed;
  LayoutPrior prior;
  SkyToken sky;
  MainToken main;
  MidToken mids[3];
  int midCount;
  ForegroundToken foregrounds[3];
  int foregroundCount;
  DetailToken details[6];
  int detailCount;
  Palette palette;
  int focalX;
  int vanishingX;
  int vanishingY;
  int skyHeight;
  int diagonalDirection;
  int mainPeakX;
  int peakCount;
  int treeDensity;
  int fogLevel;
  int waterMouthX;
};

Scene buildScene(uint32_t seed);
const char* layoutName(LayoutPrior value);
const char* skyName(SkyToken value);
const char* mainName(MainToken value);
const char* midName(MidToken value);
const char* foregroundName(ForegroundToken value);
const char* detailName(DetailToken value);
