precision mediump float;

layout(location = 0) out vec4 color;

uniform float     u_time;
uniform float     u_min_depth;
uniform float     u_max_depth;
uniform float     u_water_height;
uniform float     u_distortion_scale;
uniform float     u_distortion_speed;
uniform float     u_distortion_strength;
uniform float     u_specular_pow;
uniform float     u_highlight_pow;
uniform float     u_highlight_scale;
uniform float     u_specular_intensity;
uniform vec2      u_resolution;
uniform vec3      u_shore_color;
uniform vec3      u_deep_color;
uniform vec3      u_base_color;
uniform vec3      u_ambient_color;
uniform vec3      u_camera_position;
uniform mat4      u_inv_view;
uniform mat4      u_inv_projection;
uniform sampler2D u_depth_buffer;

#include "common/utils.glsl"
#include "common/noise.glsl"

vec2 distort_uv(vec2 uv)
{
    vec2 p = uv * u_distortion_scale + u_time * u_distortion_speed;

    float n1 = vnoise(p);
    float n2 = vnoise(p + 37.0);

    vec2  offset = (vec2(n1, n2) - 0.5) * u_distortion_strength;

    return uv + offset;
}

mat2 rotate_2d(float r)
{
    return mat2(vec2(cos(r), sin(r)), vec2(-sin(r), cos(r)));
}

void main()
{
    vec2  uv       = gl_FragCoord.xy / u_resolution;
    vec2  ndc      = uv * 2.0 - 1.0;
    float depth    = texture(u_depth_buffer, uv).r;
    vec3  position = depth_to_world_pos(depth, ndc, u_inv_projection, u_inv_view);

    float diff0 = u_water_height - position.y;

    if (diff0 <= 0.0)
    {
        discard;
    }

    uv       = distort_uv(uv); 
    depth    = texture(u_depth_buffer, uv).r;
    ndc      = uv * 2.0 - 1.0;
    position = depth_to_world_pos(depth, ndc, u_inv_projection, u_inv_view);

    float diff1 = u_water_height - position.y;

    float tide = 0.5 + 0.5 * sin(u_time * 2.0) * u_min_depth;

    float t1 = saturate(diff0 / (u_min_depth + tide));
    float t2 = saturate(diff1 / u_max_depth);

    vec3 shallow = mix(u_shore_color, u_deep_color, t1);
    vec3 deep    = mix(u_deep_color,  u_base_color, t2);
    vec3 final   = mix(shallow, deep, t1 * t1);

    vec3  view_direction = normalize(position - u_camera_position);

    float denom = (abs(view_direction.y) >= 1e-6) ? view_direction.y : (view_direction.y >= 0.0 ? 1e-6 : -1e-6);
    float plane = max((u_water_height - u_camera_position.y) / denom, 0.0);

    vec3  surface  = u_camera_position + view_direction * plane;
    vec2  wave_uv  = surface.xz * u_highlight_scale;
    vec2  wave_n   = vec2(0.0);
    vec2  wave_sum = vec2(0.0);

    float S   = 8.0;
    mat2  rot = rotate_2d(1.0);

    for (int k = 0; k < 12; ++k)
    {
        wave_uv *= rot;
        wave_n  *= rot;

        vec2 q   = wave_uv * S + vec2(float(k)) + wave_n + u_time * 0.1;

        wave_n   += sin(q);
        wave_sum += cos(q) / S;

        S *= 1.2;
    }

    float wave_len       = max(length(wave_sum), 0.001);
    float wbase_raw      = (wave_sum.x + wave_sum.y + 0.4) + 0.005 / wave_len;
    float wbase          = max(wbase_raw, 0.0);
    vec3  wave_highlight = vec3(1.0) * pow(wbase, u_highlight_pow);

    float H   = wbase_raw;
    float dHx = dFdx(H);
    float dHy = dFdy(H);

    vec3 N = normalize(vec3(-dHx, -dHy, 1.0));
    vec3 L = normalize(vec3(1.0));

    float spec         = pow(max(dot(N, L), 0.0), u_specular_pow) * u_specular_intensity;
    float brightness   = clamp(dot(wave_highlight, vec3(0.299, 0.587, 0.114)), 0.0, 10.0);
    float blend_factor = smoothstep(1.3, 1.301, brightness);

    vec3 final_spec = mix(final, wave_highlight, blend_factor) + spec;

    color = vec4(final_spec, 1.0) * vec4(u_ambient_color, 1.0);
}

