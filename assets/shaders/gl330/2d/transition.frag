precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
{
    vec2 texcoord;
} fs_in;

uniform float     u_ease;
uniform float     u_cutoff;
uniform vec2      u_resolution;
uniform sampler2D u_texture;

void main()
{
    vec2 center = vec2(0.5);
    vec2 d      = fs_in.texcoord - center;
    vec2 extent = vec2(max(center.x, 1.0 - center.x), max(center.y, 1.0 - center.y));

    float aspect = u_resolution.x / u_resolution.y;

    d.x      *= aspect;
    extent.x *= aspect;

    float r      = length(extent);
    float map    = 1.0 - (length(d) / r);
    float cutoff = u_cutoff + u_cutoff / u_ease;
    float blend  = clamp((cutoff - map) * u_ease, 0.0, 1.0);

    color = mix(texture(u_texture, fs_in.texcoord), vec4(0.0), blend);
}

