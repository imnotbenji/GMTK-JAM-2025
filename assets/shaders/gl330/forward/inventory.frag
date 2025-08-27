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

uniform vec3      u_light_direction;
uniform float     u_metallic;
uniform float     u_roughness;
uniform vec3      u_albedo;
uniform sampler2D u_texture;

#include "common/pbr.glsl"

void main()
{
    vec4 texel          = texture(u_texture, fs_in.texcoord) * vec4(u_albedo, 1.0) * vec4(fs_in.color, 1.0);
    vec3 view_direction = normalize(u_light_direction);

    if (texel.a < 1.0)
    {
        discard;
    }

    float metallic  = u_metallic;
    float roughness = u_roughness;

    vec3 result = vec3(0.0);

    result = CookTorranceBRDF(fs_in.normal, view_direction, normalize(u_light_direction), vec3(1.0), texel.rgb, roughness, metallic);

    float dot_normal_view_direction = 1.0 - abs(dot(fs_in.normal, view_direction));

    dot_normal_view_direction = max(0.0, dot_normal_view_direction * 2.0) * 0.2;

    vec3 fresnel = smoothstep(0.2, 0.7, dot_normal_view_direction) * vec3(0.5, 0.7, 1.0); 
    vec3 ambient = texel.rgb * vec3(1.0) / PI;

    result += ambient;
    // result += fresnel;
    
    result = GammaCorrect(result * PI * 1.5, 2.2);  

    color = vec4(result, 1.0);
}

