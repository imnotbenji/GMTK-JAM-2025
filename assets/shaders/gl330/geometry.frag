precision mediump float;

layout(location = 0) out vec4 normal_buffer;
layout(location = 1) out vec4 albedo_buffer;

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

uniform float     u_metallic;
uniform float     u_roughness;
uniform vec3      u_albedo;
uniform sampler2D u_texture;

#include "common/utils.glsl"

vec4 get_normal_buffer(vec3 normal, float roughness, float metallic)
{
    vec2 encoded = oct_encode(normal);

    return vec4(encoded, clamp(roughness, 0.0, 1.0), clamp(metallic, 0.0, 1.0));
}

vec4 get_albedo_buffer(vec3 texel, uint material)
{
    return vec4(texel, float(material) / 255.0);
}

void main()
{
    vec4 texel = texture(u_texture, fs_in.texcoord) * vec4(u_albedo, 1.0) * vec4(fs_in.color, 1.0) + vec4(fs_in.tint, 0.0);

    if (texel.a < 0.4)
    {
        discard;
    }

    normal_buffer = get_normal_buffer(fs_in.normal, u_roughness, u_metallic);
    albedo_buffer = get_albedo_buffer(texel.rgb, fs_in.material);
}

