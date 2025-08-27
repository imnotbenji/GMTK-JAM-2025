#ifndef GAME_GRID_H
#define GAME_GRID_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HEX_GRID_NEIGHBORS_COUNT (6)
#define HEX_GRID_RANGE_COUNT(n)  (1 + 3 * (n) * ((n) + 1))

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        HEX_GRID_ORIENTATION_HORZ,
        HEX_GRID_ORIENTATION_VERT,
    } hex_grid_orientation_t;

    typedef struct hex_grid_t
    {
        hex_grid_orientation_t orientation;

        size_t rows;
        size_t cols;
    } hex_grid_t;

    int  hex_grid_get_index_at(hex_grid_t grid, int q, int r);
    bool hex_grid_is_valid_at(hex_grid_t grid, int q, int r);

    void hex_grid_get_axial_vert_at(int row, int col, int* q, int* r);
    void hex_grid_get_axial_horz_at(int row, int col, int* q, int* r);

    void hex_grid_axial_round(float qf, float rf, int* q, int* r);

    int hex_grid_get_distance_between(int q1, int r1, int q2, int r2);

    void hex_grid_get_neighbors_at(hex_grid_t grid, int q, int r, int neighbors[HEX_GRID_NEIGHBORS_COUNT][2]);

    void hex_grid_get_range_at(hex_grid_t grid, int q, int r, int n, int results[][2]);
    int  hex_grid_get_range_intersects_at(hex_grid_t grid, int q1, int r1, int n1, int q2, int r2, int n2, int results[][2]);

    int hex_grid_get_line_between(int q1, int r1, int q2, int r2, int result[][2]);

#ifndef GAME_GRID_VIEW_H
#define GAME_GRID_VIEW_H

    typedef int (*hex_grid_view_cb)(const hex_grid_t* grid, int q, int r, const void* data);

    typedef struct
    {
        hex_grid_t grid;

        int (*view)[2];
        int (*temp)[2];
        int (*line)[2];

        hex_grid_view_cb view_cb;

        size_t range;
        size_t view_len;

        void* data;
    } hex_grid_view_t;

    hex_grid_view_t* hex_grid_view_new(hex_grid_t grid, int n);
    void             hex_grid_view_free(hex_grid_view_t* view);

    bool hex_grid_get_visible_range_at(hex_grid_view_t* grid_view, int q, int r);

#endif  // GAME_GRID_VIEW_H

#ifndef GAME_GRID_PATH_H
#define GAME_GRID_PATH_H

    typedef int (*hex_grid_cost_cb)(const hex_grid_t* grid, int q, int r, const void* data);
    typedef bool (*hex_grid_skip_cb)(const hex_grid_t* grid, int q, int r, const void* data);

    typedef struct
    {
        int   q, r;
        float priority;
    } hex_grid_queue_node_t;

    typedef struct
    {
        hex_grid_t grid;

        hex_grid_cost_cb cost_cb;
        hex_grid_skip_cb skip_cb;

        int (*temp)[2];
        int (*path)[2];

        int* came_from;
        int* cost_so_far;

        hex_grid_queue_node_t* frontier;

        size_t path_len;
        size_t frontier_len;

        void* data;
    } hex_grid_path_t;

    hex_grid_path_t* hex_grid_path_new(hex_grid_t grid);
    void             hex_grid_path_free(hex_grid_path_t* path);

    bool hex_grid_find_path_to(hex_grid_path_t* path, int qa, int ra, int qb, int rb);

#endif  // GAME_GRID_PATH_H

#ifdef __cplusplus
}
#endif

#endif  // GAME_GRID_H
