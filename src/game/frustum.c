#include "game/frustum.h"

static inline bool aabb_vs_planes(const vec3 bounds[2], const vec4 planes[6]);

static bool frustum_bounds_check_collision_plane(tini_bvh_bounds_t bounds, const vec4 plane);
static bool frustum_bounds_check_collision_frustum(tini_bvh_bounds_t bounds, const vec4 planes[6]);
static void frustum_node_check_collision(const tini_bvh_tree_t* bvh, tini_bvh_index_t index, const float planes[6][4], const vec3 bounds[2], tini_bvh_index_t* pass, size_t* count);
static void frustum_tree_check_sollision(const tini_bvh_tree_t* bvh, const float planes[6][4], const float bounds[2][3], tini_bvh_index_t* pass, size_t* count);

void frustum_get_planes(mat4 matrix, vec4 planes[6])
{
    vec4 dest[6];

    glm_frustum_planes(matrix, dest);

    for (int i = 0; i < 6; i++)
    {
        planes[i][0] = dest[i][0];
        planes[i][1] = dest[i][1];
        planes[i][2] = dest[i][2];
        planes[i][3] = dest[i][3];
    }
}

void frustum_get_bounds(mat4 matrix, vec3 bounds[2])
{
    vec4 corners[8];
    mat4 inv_matrix;

    glm_mat4_inv(matrix, inv_matrix);
    glm_frustum_corners(inv_matrix, corners);
    glm_frustum_box(corners, GLM_MAT4_IDENTITY, bounds);
}

void frustum_get_corners(mat4 matrix, vec4 corners[8])
{
    mat4 inv_matrix;

    glm_mat4_inv(matrix, inv_matrix);
    glm_frustum_corners(inv_matrix, (vec4*)corners);
}

void frustum_get_visible(const tini_bvh_tree_t* bvh, mat4 matrix, tini_bvh_index_t* pass, size_t* count)
{
    float planes[6][4];
    float bounds[2][3];

    *count = 0;

    frustum_get_planes(matrix, (vec4*)planes);
    frustum_get_bounds(matrix, bounds);

    frustum_tree_check_sollision(bvh, planes, bounds, pass, count);
}

static bool frustum_bounds_check_collision_plane(tini_bvh_bounds_t bounds, const vec4 plane)
{
    vec3 positiveVertex;

    for (int i = 0; i < 3; i++)
    {
        if (plane[i] >= 0)
        {
            positiveVertex[i] = bounds.max[i];
        }
        else
        {
            positiveVertex[i] = bounds.min[i];
        }
    }

    float dot = glm_vec4_dot((float*)plane, (vec4){positiveVertex[0], positiveVertex[1], positiveVertex[2], 1});

    if (dot < 0)
    {
        return false;
    }

    return true;
}

static bool frustum_bounds_check_collision(tini_bvh_bounds_t a, tini_bvh_bounds_t b)
{
    bool collision = true;

    if ((a.max[0] >= b.min[0]) && (a.min[0] <= b.max[0]))
    {
        if ((a.max[1] < b.min[1]) || (a.min[1] > b.max[1])) collision = false;
        if ((a.max[2] < b.min[2]) || (a.min[2] > b.max[2])) collision = false;
    }
    else
    {
        collision = false;
    }

    return collision;
}

static bool frustum_bounds_check_collision_frustum(tini_bvh_bounds_t bounds, const float planes[6][4])
{
    for (int i = 0; i < 6; i++)
    {
        if (!frustum_bounds_check_collision_plane(bounds, planes[i]))
        {
            return false;
        }
    }

    return true;
}

static void frustum_node_check_collision(const tini_bvh_tree_t* bvh, tini_bvh_index_t index, const vec4 planes[6], const vec3 bounds[2], tini_bvh_index_t* pass, size_t* count)
{
    if (!tini_bvh_node_is_valid(bvh, index))
    {
        return;
    }

    size_t            node_count = tini_bvh_node_get_count(bvh, index);
    tini_bvh_bounds_t node       = tini_bvh_node_get_bounds(bvh, index);

    if (frustum_bounds_check_collision(
            node,
            (tini_bvh_bounds_t){
                .min = {bounds[0][0], bounds[0][1], bounds[0][2]},
                .max = {bounds[1][0], bounds[1][1], bounds[1][2]},
            }
        ))
    {
        if (tini_bvh_node_is_leaf(bvh, index))
        {
            for (int i = 0; i < node_count; ++i)
            {
                tini_bvh_index_t  offset = tini_bvh_node_index_offset(bvh, index, i);
                tini_bvh_bounds_t shape  = tini_bvh_tree_get_shape_at(bvh, offset);

                if (frustum_bounds_check_collision_frustum(shape, planes))
                {
                    pass[(*count)++] = offset;
                }
            }
        }
        else
        {
            tini_bvh_index_t left  = tini_bvh_node_get_left(bvh, index);
            tini_bvh_index_t right = tini_bvh_node_get_right(bvh, index);

            frustum_node_check_collision(bvh, left, planes, bounds, pass, count);
            frustum_node_check_collision(bvh, right, planes, bounds, pass, count);
        }
    }
}

static void frustum_tree_check_sollision(const tini_bvh_tree_t* bvh, const float planes[6][4], const float bounds[2][3], tini_bvh_index_t* pass, size_t* count)
{
    if (!tini_bvh_node_is_valid(bvh, TINI_BVH_NODE_ROOT))
    {
        return;
    }

    frustum_node_check_collision(bvh, TINI_BVH_NODE_ROOT, planes, bounds, pass, count);
}

static inline bool aabb_vs_planes(const vec3 bounds[2], const vec4 planes[6])
{
    vec3 corner;

    for (int i = 0; i < 6; ++i)
    {
        const vec4* pl = &planes[i];

        bool any_in = false;

        for (int i = 0; i < 8 && !any_in; ++i)
        {
            corner[0] = (i & 1) ? bounds[1][0] : bounds[0][0];
            corner[1] = (i & 2) ? bounds[1][1] : bounds[0][1];
            corner[2] = (i & 4) ? bounds[1][2] : bounds[0][2];

            if (glm_vec3_dot((float*)*pl, corner) + (*pl)[3] >= 0.0f)
            {
                any_in = true;
            }
        }

        if (!any_in)
        {
            return false;
        }
    }

    return true;
}

bool frustum_bounds_vs_frustum(mat4 a, mat4 b)
{
    vec3 bounds[2];
    vec4 planes[6];

    frustum_get_bounds(a, bounds);
    frustum_get_planes(b, planes);

    return aabb_vs_planes(bounds, planes);
}

bool frustum_vs_frustum(mat4 a, mat4 b)
{
    vec4 planesA[6], planesB[6];
    vec4 cornersA[8], cornersB[8];

    frustum_get_planes(a, planesA);
    frustum_get_planes(b, planesB);
    frustum_get_corners(a, cornersA);
    frustum_get_corners(b, cornersB);

    for (int p = 0; p < 6; ++p)
    {
        bool any_in = false;

        for (int c = 0; c < 8 && !any_in; ++c)
        {
            if (glm_vec3_dot((float*)planesA[p], (float*)cornersB[c]) + planesA[p][3] >= 0.0f)
            {
                any_in = true;
            }
        }

        if (!any_in)
        {
            return false;
        }
    }

    for (int p = 0; p < 6; ++p)
    {
        bool any_in = false;

        for (int c = 0; c < 8 && !any_in; ++c)
        {
            if (glm_vec3_dot((float*)planesB[p], (float*)cornersA[c]) + planesB[p][3] >= 0.0f)
            {
                any_in = true;
            }
        }

        if (!any_in)
        {
            return false;
        }
    }

    return true;
}
