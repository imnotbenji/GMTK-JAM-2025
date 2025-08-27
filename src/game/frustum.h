#ifndef CAMERA_FRUSTUM_H
#define CAMERA_FRUSTUM_H

#include <stdint.h>

#include "cglm.h"

#include "tini_bvh.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void frustum_get_planes(mat4 matrix, vec4 planes[6]);
    void frustum_get_bounds(mat4 matrix, vec3 bounds[2]);
    void frustum_get_corners(mat4 matrix, vec4 corners[8]);
    void frustum_get_visible(const tini_bvh_tree_t* bvh, mat4 matrix, tini_bvh_index_t* pass, size_t* count);

    bool frustum_bounds_vs_frustum(mat4 a, mat4 b);
    bool frustum_vs_frustum(mat4 a, mat4 b);

#ifdef __cplusplus
}
#endif

#endif
