layout(location = 0) in vec3  a_position;
layout(location = 1) in vec3  a_normal;
layout(location = 2) in vec2  a_texcoord;
layout(location = 3) in vec3  a_color;
#ifdef INSTANCED
layout(location = 4) in vec3  a_tint;
layout(location = 5) in uint  a_material;
layout(location = 6) in mat4  a_model;
#else
uniform mat4 u_model;
uniform vec3 u_tint;
uniform uint u_material;
#endif

uniform mat4 u_view;
uniform mat4 u_projection;

out VS_OUT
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
} vs_out;

void main()
{    
    vec4 position = vec4(a_position,  1.0);
    vec4 normal   = vec4(a_normal, 1.0);

#ifdef INSTANCED
    mat4 model = a_model;
#else
    mat4 model = u_model;
#endif

    vs_out.position  = (model * position).xyz;
    vs_out.normal    = normalize((transpose(inverse(model)) * normal).xyz);
    vs_out.texcoord  = a_texcoord;
    vs_out.color     = a_color;
    vs_out.model     = model;
    vs_out.inv_model = inverse(model);
#ifdef INSTANCED
    vs_out.tint      = a_tint;
    vs_out.material  = a_material;
#else
    vs_out.tint      = u_tint;
    vs_out.instance  = gl_InstanceID;
    vs_out.material  = u_material;
#endif

    gl_Position = u_projection * u_view * model * position;
}

