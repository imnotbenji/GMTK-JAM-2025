#define STB_PERLIN_IMPLEMENTATION
#include "stb_perlin.h"

#include "game/utils.h"

double game_utils_map_get_island_height(int x, int y, int width, int height, float off_x, float off_y, float noise_scale, float lacunarity, float gain, int octaves)
{
    double u = (double)x / (double)(width - 1);
    double v = (double)y / (double)(height - 1);

    double nx = 2 * u - 1;
    double ny = 2 * v - 1;

    double dist = fmax(fabs(nx), fabs(ny));

    float fx = (float)(u * noise_scale + off_x);
    float fy = (float)(v * noise_scale + off_y);

    float fbm = stb_perlin_fbm_noise3(fx, fy, 0, lacunarity, gain, octaves);

    double norm = (fbm * 0.5) + 0.5;
    double d    = 1.0 - dist;

    return (d + norm) * 0.5;
}

double game_utils_map_get_terrain_height(int x, int y, int width, int height, float off_x, float off_y, float noise_scale, float lacunarity, float gain, int octaves)
{
    double u = (double)x / (double)(width - 1);
    double v = (double)y / (double)(height - 1);

    float fx = (float)(u * noise_scale + off_x);
    float fy = (float)(v * noise_scale + off_y);

    float fbm = stb_perlin_fbm_noise3(fx, fy, 0, lacunarity, gain, octaves);

    double norm = (fbm * 0.5) + 0.5;

    return norm;
}
