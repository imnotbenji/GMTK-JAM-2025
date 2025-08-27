#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "game/grid.h"

#define SQRT3 (1.73205080756887729352)

int hex_grid_get_index_at(hex_grid_t grid, int q, int r)
{
    int row, col;

    if (grid.orientation == HEX_GRID_ORIENTATION_VERT)
    {
        row = r;
        col = q + (r / 2);
    }
    else
    {
        col = q;
        row = r + (q / 2);
    }

    if (row < 0 || row >= grid.rows || col < 0 || col >= grid.cols)
    {
        return -1;
    }

    return row * grid.cols + col;
}

bool hex_grid_is_valid_at(hex_grid_t grid, int q, int r)
{
    if (grid.orientation == HEX_GRID_ORIENTATION_VERT)
    {
        int row = r;
        int col = q + (r / 2);

        return (row >= 0 && row < grid.rows && col >= 0 && col < grid.cols);
    }
    else
    {
        int col = q;
        int row = r + (q / 2);

        return (row >= 0 && row < grid.rows && col >= 0 && col < grid.cols);
    }
}

void hex_grid_get_axial_vert_at(int row, int col, int* q, int* r)
{
    *r = row;
    *q = col - (row / 2);
}

void hex_grid_get_axial_horz_at(int row, int col, int* q, int* r)
{
    *q = col;
    *r = row - (col / 2);
}

void hex_grid_axial_round(float qf, float rf, int* q, int* r)
{
    float sf = -qf - rf;

    int qi = (int)lroundf(qf);
    int ri = (int)lroundf(rf);
    int si = (int)lroundf(sf);

    float q_diff = fabsf(qi - qf);
    float r_diff = fabsf(ri - rf);
    float s_diff = fabsf(si - sf);

    if (q_diff > r_diff && q_diff > s_diff)
    {
        qi = -ri - si;
    }
    else if (r_diff > s_diff)
    {
        ri = -qi - si;
    }
    else
    {
        si = -qi - ri;
    }

    *q = qi;
    *r = ri;
}

int hex_grid_get_distance_between(int q1, int r1, int q2, int r2)
{
    int dq = q2 - q1;
    int dr = r2 - r1;
    int ds = -dq - dr;

    return (abs(dq) + abs(dr) + abs(ds)) / 2;
}

void hex_grid_get_neighbors_at(hex_grid_t grid, int q, int r, int neighbors[HEX_GRID_NEIGHBORS_COUNT][2])
{
    static const int axial_directions[6][2] = {
        {1, 0},   //
        {1, -1},  //
        {0, -1},  //
        {-1, 0},  //
        {-1, 1},  //
        {0, 1},   //
    };

    for (int i = 0; i < HEX_GRID_NEIGHBORS_COUNT; ++i)
    {
        int nq = q + axial_directions[i][0];
        int nr = r + axial_directions[i][1];

        neighbors[i][0] = nq;
        neighbors[i][1] = nr;
    }
}

void hex_grid_get_range_at(hex_grid_t grid, int q, int r, int n, int results[][2])
{
    int index = 0;

    for (int dq = -n; dq <= n; ++dq)
    {
        int r_min = (-n > -dq - n) ? -n : (-dq - n);
        int r_max = (n < -dq + n) ? n : (-dq + n);

        for (int dr = r_min; dr <= r_max; ++dr)
        {
            results[index][0] = q + dq;
            results[index][1] = r + dr;

            ++index;
        }
    }
}

int hex_grid_get_range_intersects_at(hex_grid_t grid, int q1, int r1, int n1, int q2, int r2, int n2, int results[][2])
{
    int q1_min = q1 - n1;
    int q1_max = q1 + n1;
    int r1_min = r1 - n1;
    int r1_max = r1 + n1;
    int s1     = -(q1 + r1);
    int s1_min = s1 - n1;
    int s1_max = s1 + n1;

    int q2min = q2 - n2;
    int q2max = q2 + n2;
    int r2min = r2 - n2;
    int r2max = r2 + n2;
    int s2    = -(q2 + r2);
    int s2min = s2 - n2;
    int s2max = s2 + n2;

    int q_min = (q1_min > q2min) ? q1_min : q2min;
    int q_max = (q1_max < q2max) ? q1_max : q2max;
    int r_min = (r1_min > r2min) ? r1_min : r2min;
    int r_max = (r1_max < r2max) ? r1_max : r2max;
    int s_min = (s1_min > s2min) ? s1_min : s2min;
    int s_max = (s1_max < s2max) ? s1_max : s2max;

    if (q_max < q_min || r_max < r_min || s_max < s_min)
    {
        return 0;
    }

    int count = 0;

    for (int q = q_min; q <= q_max; ++q)
    {
        int r_low  = (r_min > -s_max - q) ? r_min : (-s_max - q);
        int r_high = (r_max < -s_min - q) ? r_max : (-s_min - q);

        if (r_high >= r_low)
        {
            for (int r = r_low; r <= r_high; r++)
            {
                results[count][0] = q;
                results[count][1] = r;

                ++count;
            }
        }
    }

    return count;
}

int hex_grid_get_line_between(int q1, int r1, int q2, int r2, int result[][2])
{
    int n = hex_grid_get_distance_between(q1, r1, q2, r2);

    if (n == 0)
    {
        result[0][0] = q1;
        result[0][1] = r1;

        return 1;
    }

    int count = 0;

    for (int i = 0; i <= n; ++i)
    {
        float t = (float)i / (float)n;

        float qf = q1 + (q2 - q1) * t;
        float rf = r1 + (r2 - r1) * t;

        int rq, rr;

        hex_grid_axial_round(qf, rf, &rq, &rr);

        result[count][0] = rq;
        result[count][1] = rr;

        ++count;
    }

    return count;
}

#ifdef GAME_GRID_VIEW_H

hex_grid_view_t* hex_grid_view_new(hex_grid_t grid, int n)
{
    hex_grid_view_t* grid_view = (hex_grid_view_t*)malloc(sizeof(hex_grid_view_t));

    assert(grid_view);

    size_t max_line_len = sqrtf((grid.rows * grid.rows) + (grid.cols * grid.cols));

    int (*view)[2] = (int (*)[2])malloc(HEX_GRID_RANGE_COUNT(n) * 2 * sizeof(int));
    int (*temp)[2] = (int (*)[2])malloc(HEX_GRID_RANGE_COUNT(n) * 2 * sizeof(int));
    int (*line)[2] = (int (*)[2])malloc(max_line_len * 2 * sizeof(int));

    assert(view);
    assert(temp);
    assert(line);

    grid_view->grid = grid;

    grid_view->view = view;
    grid_view->temp = temp;
    grid_view->line = line;

    grid_view->range    = n;
    grid_view->view_len = 0;

    grid_view->view_cb = NULL;

    return grid_view;
}

void hex_grid_view_free(hex_grid_view_t* grid_view)
{
    if (!grid_view)
    {
        return;
    }

    free(grid_view->view);
    free(grid_view->temp);
    free(grid_view->line);
    free(grid_view);
}

bool hex_grid_get_visible_range_at(hex_grid_view_t* grid_view, int q, int r)
{
    int        n    = grid_view->range;
    hex_grid_t grid = grid_view->grid;

    hex_grid_get_range_at(grid_view->grid, q, r, n, grid_view->temp);

    int found = 0;

    for (int i = 0; i < HEX_GRID_RANGE_COUNT(n); ++i)
    {
        int q2 = grid_view->temp[i][0];
        int r2 = grid_view->temp[i][1];

        if (!hex_grid_is_valid_at(grid, q2, r2))
        {
            continue;
        }

        int (*line)[2] = grid_view->line;
        int line_len   = hex_grid_get_line_between(q, r, q2, r2, line);

        int max_height = 0;

        for (int j = 0; j < line_len; ++j)
        {
            int line_q = line[j][0];
            int line_r = line[j][1];

            int height = 0;

            if (grid_view->view_cb != NULL)
            {
                height = grid_view->view_cb(&grid, line_q, line_r, grid_view->data);
            }

            if (height >= max_height)
            {
                max_height = height;

                bool already_found = false;

                for (int k = 0; k < found; ++k)
                {
                    if (grid_view->view[k][0] == line_q && grid_view->view[k][1] == line_r)
                    {
                        already_found = true;

                        break;
                    }
                }

                if (!already_found)
                {
                    grid_view->view[found][0] = line_q;
                    grid_view->view[found][1] = line_r;

                    ++found;
                }
            }
        }
    }

    grid_view->view_len = found;

    return found > 0;
}

#endif  // GAME_GRID_VIEW_H

#ifdef GAME_GRID_PATH_H

hex_grid_path_t* hex_grid_path_new(hex_grid_t grid)
{
    hex_grid_path_t* grid_path = (hex_grid_path_t*)malloc(sizeof(hex_grid_path_t));

    assert(grid_path);

    int max_nodes = grid.rows * grid.cols;

    hex_grid_queue_node_t* frontier = (hex_grid_queue_node_t*)malloc(max_nodes * sizeof(hex_grid_queue_node_t));

    int* came_from   = (int*)malloc(max_nodes * sizeof(int));
    int* cost_so_far = (int*)malloc(max_nodes * sizeof(int));

    assert(frontier);
    assert(came_from);
    assert(cost_so_far);

    int (*temp)[2] = (int (*)[2])malloc(2 * max_nodes * sizeof(int));
    int (*path)[2] = (int (*)[2])malloc(2 * max_nodes * sizeof(int));

    assert(temp);
    assert(path);

    grid_path->grid = grid;

    grid_path->temp = temp;
    grid_path->path = path;

    grid_path->frontier    = frontier;
    grid_path->came_from   = came_from;
    grid_path->cost_so_far = cost_so_far;

    grid_path->path_len     = 0;
    grid_path->frontier_len = 0;

    grid_path->cost_cb = NULL;
    grid_path->skip_cb = NULL;

    return grid_path;
}

void hex_grid_path_free(hex_grid_path_t* path)
{
    if (!path)
    {
        return;
    }

    free(path->temp);
    free(path->path);
    free(path->frontier);
    free(path->came_from);
    free(path->cost_so_far);
    free(path);
}

bool hex_grid_find_path_to(hex_grid_path_t* grid_path, int qa, int ra, int qb, int rb)
{
    int rows = grid_path->grid.rows;
    int cols = grid_path->grid.cols;

    int max_nodes = rows * cols;

    if (max_nodes <= 0)
    {
        return false;
    }

    if (!hex_grid_is_valid_at(grid_path->grid, qa, ra) || !hex_grid_is_valid_at(grid_path->grid, qb, rb))
    {
        return false;
    }

    int (*temp)[2] = grid_path->temp;
    int (*path)[2] = grid_path->path;

    hex_grid_queue_node_t* frontier = grid_path->frontier;

    int* came_from   = grid_path->came_from;
    int* cost_so_far = grid_path->cost_so_far;

    grid_path->path_len     = 0;
    grid_path->frontier_len = 0;

    memset(temp, 0, 2 * max_nodes * sizeof(int));
    memset(path, 0, 2 * max_nodes * sizeof(int));
    memset(frontier, 0, max_nodes * sizeof(hex_grid_queue_node_t));
    memset(came_from, 0, max_nodes * sizeof(int));
    memset(cost_so_far, 0, max_nodes * sizeof(int));

    for (int i = 0; i < max_nodes; ++i)
    {
        came_from[i]   = -1;
        cost_so_far[i] = -1;
    }

    int a_idx = hex_grid_get_index_at(grid_path->grid, qa, ra);
    int b_idx = hex_grid_get_index_at(grid_path->grid, qb, rb);

    cost_so_far[a_idx] = 0;

    frontier[grid_path->frontier_len++] = (hex_grid_queue_node_t){qa, ra, 0.0f};

    while (grid_path->frontier_len > 0)
    {
        int best = 0;

        for (int i = 1; i < grid_path->frontier_len; ++i)
        {
            if (frontier[i].priority < frontier[best].priority)
            {
                best = i;
            }
        }

        hex_grid_queue_node_t current = frontier[best];

        frontier[best] = frontier[--grid_path->frontier_len];

        int curr_idx = hex_grid_get_index_at(grid_path->grid, current.q, current.r);

        if (curr_idx == b_idx)
        {
            break;
        }

        int neighbors[HEX_GRID_NEIGHBORS_COUNT][2];

        hex_grid_get_neighbors_at(grid_path->grid, current.q, current.r, neighbors);

        for (int i = 0; i < HEX_GRID_NEIGHBORS_COUNT; ++i)
        {
            int nq = neighbors[i][0];
            int nr = neighbors[i][1];

            if (!hex_grid_is_valid_at(grid_path->grid, nq, nr))
            {
                continue;
            }

            int  cost = 1;
            bool skip = false;

            if (grid_path->cost_cb != NULL)
            {
                cost = grid_path->cost_cb(&grid_path->grid, nq, nr, grid_path->data);
            }

            if (grid_path->skip_cb != NULL)
            {
                skip = grid_path->skip_cb(&grid_path->grid, nq, nr, grid_path->data);
            }

            if (skip)
            {
                continue;
            }

            int new_cost = cost_so_far[curr_idx] + cost;
            int next_idx = hex_grid_get_index_at(grid_path->grid, nq, nr);

            if (cost_so_far[next_idx] < 0 || new_cost < cost_so_far[next_idx])
            {
                cost_so_far[next_idx] = new_cost;
                came_from[next_idx]   = curr_idx;

                float distance = hex_grid_get_distance_between(nq, nr, qb, rb) * cost;
                float priority = (float)new_cost + distance;

                frontier[grid_path->frontier_len++] = (hex_grid_queue_node_t){nq, nr, priority};
            }
        }
    }

    grid_path->path_len = 0;

    if (cost_so_far[b_idx] >= 0)
    {
        int count = 0;

        for (int idx = b_idx; idx != -1; idx = came_from[idx])
        {
            int row = idx / cols;
            int col = idx % cols;

            int temp_q, temp_r;

            switch (grid_path->grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &temp_q, &temp_r); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &temp_q, &temp_r); break;
            }

            temp[count][0] = temp_q;
            temp[count][1] = temp_r;

            ++count;
        }

        for (int i = 0; i < count; ++i)
        {
            path[i][0] = temp[count - 1 - i][0];
            path[i][1] = temp[count - 1 - i][1];
        }

        grid_path->path_len = count;
    }

    return grid_path->path_len > 0;
}

#endif  // GAME_GRID_PATH_H
