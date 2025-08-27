#ifndef GAME_UTILS_H
#define GAME_UTILS_H

#include "cglm.h"

#ifdef __cplusplus
extern "C"
{
#endif

    double game_utils_map_get_island_height(int x, int y, int width, int height, float off_x, float off_y, float noise_scale, float lacunarity, float gain, int octaves);
    double game_utils_map_get_terrain_height(int x, int y, int width, int height, float off_x, float off_y, float noise_scale, float lacunarity, float gain, int octaves);

#ifdef __cplusplus
}
#endif

#endif  // GAME_UTILS_H
