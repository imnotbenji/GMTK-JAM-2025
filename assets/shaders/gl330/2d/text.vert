layout(location = 0) in vec2  a_uv;
layout(location = 1) in vec2  a_position;
layout(location = 2) in vec2  a_size;
layout(location = 3) in vec2  a_offset;
layout(location = 4) in vec4  a_tint;
layout(location = 5) in vec4  a_shadow;
layout(location = 6) in vec4  a_border;
layout(location = 7) in int   a_type;
layout(location = 8) in float a_radius;
layout(location = 9) in float a_thickness;

out VS_OUT
{
    smooth vec2  uv;
    smooth vec2  size;
    smooth vec2  offset;
    smooth vec4  tint;
    smooth vec4  shadow;
    smooth vec4  border;
    smooth float radius;
    smooth float thickness;
    flat   int   type;
} vs_out;

uniform mat4 u_matrix;

void main()
{
    vs_out.uv        = a_uv;
    vs_out.size      = a_size;
    vs_out.offset    = a_offset;
    vs_out.tint      = a_tint;
    vs_out.shadow    = a_shadow;
    vs_out.border    = a_border;
    vs_out.type      = a_type;
    vs_out.radius    = a_radius;
    vs_out.thickness = a_thickness;

    gl_Position = u_matrix * vec4(a_position, 0.0, 1.0);
}

