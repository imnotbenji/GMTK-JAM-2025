precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
{
    vec2 texcoord;
} fs_in;

uniform vec3  u_ambient_color;
uniform vec3  u_camera_position;
uniform mat4  u_inv_view;
uniform mat4  u_inv_projection;

uniform sampler2D u_normal_buffer;
uniform sampler2D u_albedo_buffer;
uniform sampler2D u_depth_buffer;

#ifdef HAS_LIGHTING
    uniform vec3  u_light_color;
    uniform vec3  u_light_direction;
#endif

#ifdef HAS_SHADOWS
    #ifndef HAS_LIGHTING
        #error "HAS_LIGHTING must be defined"
    #endif

    #ifndef SHADOWMAP_PER_ROW
        #error "SHADOWMAP_PER_ROW must be defined"
    #endif

    #ifndef SHADOWMAP_TEXTURE_SIZE
        #error "SHADOWMAP_TEXTURE_SIZE must be defined"
    #endif

    #define SHADOWMAP_ATLAS_SIZE (SHADOWMAP_PER_ROW * SHADOWMAP_TEXTURE_SIZE)

    uniform mat4      u_shadows;
    uniform sampler2D u_shadows_buffer;
    
    const float SHADOW_BIAS   = 0.000;
    const float NORMAL_OFFSET = 0.01;
    
    float shadow_get_amount(vec3 normal, vec3 position);
    float shadow_get_depth(vec2 coords);
#endif

#define MATERIAL_NONE     (0u)
#define MATERIAL_FRESNEL  (1u << 1)
#define MATERIAL_EMISSIVE (1u << 2)

#include "common/pbr.glsl"
#include "common/utils.glsl"

void main()
{
    float depth = texture(u_depth_buffer, fs_in.texcoord).r;
    
    if (depth >= 0.999999)
    {
        discard;
    }

    vec2 ndc = fs_in.texcoord * 2.0 - 1.0;

    vec4 normal_buffer = texture(u_normal_buffer, fs_in.texcoord);
    vec4 albedo_buffer = texture(u_albedo_buffer, fs_in.texcoord);

    vec3 position       = depth_to_world_pos(depth, ndc, u_inv_projection, u_inv_view);
    vec3 normal         = oct_decode(normal_buffer.xy);
    vec3 texel          = albedo_buffer.rgb;
    vec3 view_direction = normalize(u_camera_position - position);

    float metallic  = normal_buffer.w;
    float roughness = normal_buffer.z;

    uint material = uint(albedo_buffer.a * 255.0);

    vec3 result = vec3(0.0);

#ifdef HAS_LIGHTING
    result = CookTorranceBRDF(normal, view_direction, normalize(-u_light_direction), u_light_color, texel, roughness, metallic);

#ifdef HAS_SHADOWS
    float shadow = shadow_get_amount(normal, position);

    result *= (1.0 - shadow);
#endif
#endif

    vec3 ambient = texel * u_ambient_color / PI;

    result += ambient;

    if ((material & MATERIAL_EMISSIVE) != 0u)
    {
        result = texel;
    }

    if ((material & MATERIAL_FRESNEL) != 0u)
    {
        vec3 fresnel = FresnelRimHighlight(normal, view_direction, vec3(0.5, 0.7, 1.0), 0.9, 2.0, 0.15);

        result += fresnel;
    }

    // result = ACESTonemap(result * PI);
    result = GammaCorrect(result * PI, 2.2);  

    color = vec4(result, 1.0);
}

#ifdef HAS_SHADOWS 
    float shadow_get_amount(vec3 normal, vec3 position)
    {   
        vec4 shadow = u_shadows * vec4(position + (NORMAL_OFFSET * normal), 1.0);
        vec3 coords = (shadow.xyz / shadow.w) * 0.5 + 0.5;

        bvec4 frustum = bvec4(
            coords.x >= 0.0,
            coords.x <= 1.0,
            coords.y >= 0.0,
            coords.y <= 1.0
        );
    
        bool  in_frustum   = all(frustum);
        bvec2 frustum_test = bvec2(in_frustum, coords.z <= 1.0);
    
        if (!all(frustum_test))
        {
            return 0.0;
        }

        float closest_depth = shadow_get_depth(coords.xy);
        float current_depth = coords.z;
                
        if (coords.z > 1.0)
        {
            return 0.0;
        }

        return current_depth - SHADOW_BIAS > closest_depth ? 1.0 : 0.0;
    }
    
    float shadow_get_depth(vec2 coords)
    {
        vec2 coords_size = vec2(SHADOWMAP_TEXTURE_SIZE) / float(SHADOWMAP_ATLAS_SIZE);
    
        return texture(u_shadows_buffer, coords * coords_size).r;
    }
#endif

