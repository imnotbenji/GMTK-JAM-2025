precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
{
    vec2 uv;
    vec4 tint;
    vec4 fill;
} fs_in;

uniform sampler2D u_texture;

void main()
{
    vec4 texel = texture(u_texture, fs_in.uv);

    vec4 a = texel * fs_in.tint;
    vec4 b = fs_in.fill;

    float blend = b.a;
    float alpha = 0.0;

    if (fs_in.tint.a == 0.0)
    {
        alpha = b.a;
    }
    else
    {
        alpha = a.a;
    }

    color = vec4(mix(a, b, blend).rgb, alpha);
}

