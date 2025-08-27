#ifndef APP_CONSTANTS_H
#define APP_CONSTANTS_H

#define DEFAULT_MEMORY_BLOCK_SIZE (8192)

#define GAME_BASE_RESOLUTION      (960)
#define GAME_BASE_ASPECT          (4.0 / 3.0)
#define GAME_SCALE(resolution)    (resolution / (float)GAME_BASE_RESOLUTION)

#define SHADOWMAP_PER_ROW         (1)
#define SHADOWMAP_TEX_SIZE        (1024)
#define SHADOWMAP_ATLAS_SIZE      (SHADOWMAP_PER_ROW * SHADOWMAP_TEX_SIZE)
#define SHADOW_FRAME_PER_DRAW     (1)
#define MODEL_INSTANCE_COUNT      (1024)

#endif  // APP_CONSTANTS_H
