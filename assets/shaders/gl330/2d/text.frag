precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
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
} fs_in;

const float buffer    = 0.66;
const float smoothing = 0.0;

uniform sampler2D u_texture;

#define EPSILON (1e-5)

float box(vec2 p, vec2 b, float r)
{
    vec2 q = abs(p) - (b - vec2(r));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float distance_at(vec2 p)
{
    switch (fs_in.type)
    {
        case 0:
            return texture(u_texture, fs_in.uv).r;
            break;

        case 1:
            return box(p, fs_in.size, fs_in.radius);
            break;
    }
}

void main()
{
    vec2  p    = mix(-fs_in.size, fs_in.size, fs_in.uv);
    float dist = distance_at(p);

    float aa = max(fwidth(dist), 1e-3);

    float tint_alpha   = 0.0;
    float border_alpha = 0.0;

    switch (fs_in.type)
    {
        case 0:
            tint_alpha   = smoothstep(buffer - smoothing, buffer + smoothing, dist);
            border_alpha = smoothstep((buffer - fs_in.thickness) - smoothing, (buffer - fs_in.thickness) + smoothing, dist);
            break;

        case 1:
            tint_alpha   = smoothstep( aa, 0.0, dist); 
            border_alpha = smoothstep(-fs_in.thickness + aa, -fs_in.thickness - aa, dist);
            break;
    }

    border_alpha = clamp(border_alpha - tint_alpha, 0.0, 1.0);

    float dist_shadow  = 0.0;
    float shadow_alpha = 0.0;

    vec2 p_shadow = vec2(0.0);

    switch (fs_in.type)
    {
        case 0:
            dist_shadow  = texture(u_texture, fs_in.uv - fs_in.offset).r;
            shadow_alpha = smoothstep(buffer - smoothing, buffer + smoothing, dist_shadow);
            break;

        case 1:
            p_shadow     = p - fs_in.offset * 2.0 * fs_in.size;
            dist_shadow  = box(p_shadow, fs_in.size, fs_in.radius);
            shadow_alpha = smoothstep(aa, 0.0, dist_shadow);
            break;
    }

    shadow_alpha *= (1.0 - tint_alpha);

    vec4 rgb = fs_in.tint   * tint_alpha;
    vec4 dst = fs_in.shadow * shadow_alpha;
    vec4 src = fs_in.border * border_alpha;

    float out_alpha = src.a + (1.0 - src.a) * dst.a;
    vec3  out_color = (src.rgb * src.a + dst.rgb * dst.a * (1.0 - src.a)) / max(out_alpha, EPSILON);
    vec4  combined  = vec4(out_color, out_alpha);

    dst = combined;
    src = rgb;

    out_alpha = src.a + (1.0 - src.a) * dst.a;
    out_color = (src.rgb * src.a + dst.rgb * dst.a * (1.0 - src.a)) / max(out_alpha, EPSILON);
    combined  = vec4(out_color, out_alpha);

    color = combined;
}

