layout(location = 0) in vec3  a_position;
layout(location = 1) in vec3  a_normal;
layout(location = 4) in vec3  a_scale;
layout(location = 6) in mat4  a_model;

uniform float u_time;
uniform float u_scale;
uniform float u_noise_scale;
uniform mat4  u_view;
uniform mat4  u_projection;

float hash(vec2 p)
{
    return fract(sin(dot(p * 17.17, vec2(14.91, 67.31))) * 4791.9511);
}

float noise(vec2 x)
{
    vec2 p = floor(x);
    vec2 f = fract(x);
    
    f = f * f * (3.0 - 2.0 * f);
    
    vec2 a = vec2(1.0, 0.0);
    
    return mix(mix(hash(p + a.yy), hash(p + a.xy), f.x),
           mix(hash(p + a.yx), hash(p + a.xx), f.x), f.y);
}

float fbm(vec2 x, float time)
{
    float height    = 0.0;
    float amplitude = 0.5;
    float frequency = 0.5;
    
    for (int i = 0; i < 6; ++i)
    {
        height    += noise(x * frequency + time * vec2(4.0, 6.0) * 0.1) * amplitude;
        amplitude *= 0.5;
        frequency *= 2.0;
    }
    
    return height;
}

float fbm_triplanar(vec3 p, vec3 n, float t)
{
    vec3 w = pow(abs(n), vec3(4.0));

    w /= (w.x + w.y + w.z);

    float hXY = fbm(p.xy, t + 17.0);
    float hXZ = fbm(p.xz, t + 37.0);
    float hYZ = fbm(p.yz, t + 59.0);

    return hYZ * w.x + hXZ * w.y + hXY * w.z;
}

void main()
{    
    vec3  position = (a_model * vec4(a_position, 1.0)).xyz;
    vec3  normal   = normalize(transpose(inverse(mat3(a_model))) * a_normal);

    float h = fbm_triplanar(position * u_noise_scale, normal, u_time);

    position += normal * (h * u_scale) * a_scale;

    gl_Position = u_projection * u_view * vec4(position, 1.0);
}

