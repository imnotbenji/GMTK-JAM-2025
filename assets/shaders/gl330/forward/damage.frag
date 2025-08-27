precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
{
    smooth vec3 position;
    smooth vec3 normal;
    smooth vec2 texcoord;
    smooth vec3 color;
    smooth vec3 tint;
    smooth mat4 model;
    smooth mat4 inv_model;
    flat   int  instance;
    flat   uint material;
} fs_in;

uniform vec2      u_atlas_size;
uniform vec4      u_atlas_rect;
uniform sampler2D u_texture;

void main()
{
    vec4 rect = u_atlas_rect;
    vec2 uv   = (rect.xy + fs_in.texcoord * rect.zw + 0.5) / u_atlas_size;

    vec4 texel = texture(u_texture, uv);

    color = texel;
}

