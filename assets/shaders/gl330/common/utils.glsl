#ifndef saturate
    #define saturate(a) clamp(a, 0.0, 1.0)
#endif

float pow2(const in float x)
{
    return x * x;
}

float pow4(const in float x)
{
    float x2 = x * x;

    return x2 * x2;
}

float luminance(vec3 rgb)
{
    const vec3 weights = vec3(0.2126729, 0.7151522, 0.0721750);

	return dot(weights, rgb);
}

vec3 depth_to_world_pos(float depth, vec2 ndc, mat4 inverse_projection, mat4 inverse_view)
{
    vec4 clip_space;
    vec4 view_space;
    vec4 world_space;
    vec4 object_space; 

    clip_space   = vec4(ndc, depth * 2.0 - 1.0, 1.0);
    view_space   = inverse_projection * clip_space;
    view_space  /= view_space.w;
    world_space  = inverse_view * view_space;
    world_space /= world_space.w;

    return world_space.xyz;
}

vec3 object_to_world_pos(vec3 object_pos, mat4 model)
{
    vec4 world_space = model * vec4(object_pos, 1.0);

    return world_space.xyz;
}

vec2 world_to_screen_pos(vec3 world_pos, mat4 projection, mat4 view) 
{
    vec4 clip = projection * view * vec4(world_pos, 1.0);

    clip /= clip.w;

    return clip.xy * 0.5 + 0.5;
}

vec2 oct_encode(vec3 n)
{
    n = normalize(n);
    n /= abs(n.x) + abs(n.y) + abs(n.z);

    vec2 enc = (n.z >= 0.0) ? n.xy : (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);

    return enc * 0.5 + 0.5;
}

vec3 oct_decode(vec2 e)
{
    e = e * 2.0 - 1.0;

    vec3  n = vec3(e.x, e.y, 1.0 - abs(e.x) - abs(e.y));
    float t = clamp(-n.z, 0.0, 1.0);

    n.xy += vec2(n.x >= 0.0 ? -t : t, n.y >= 0.0 ? -t : t);

    return normalize(n);
}

