layout(location = 0) in vec2 a_uv;
layout(location = 1) in vec2 a_position;
layout(location = 2) in vec4 a_tint;
layout(location = 3) in vec4 a_fill;

out VS_OUT
{
    vec2 uv;
    vec4 tint;
    vec4 fill;
} vs_out;

uniform mat4 u_matrix;

void main()
{
    vs_out.uv   = a_uv;
    vs_out.tint = a_tint;
    vs_out.fill = a_fill;

    gl_Position = u_matrix * vec4(a_position, 0.0, 1.0);
}

