precision mediump float;

layout(location = 0) out vec4 color;

in VS_OUT
{
    vec2 texcoord;
} fs_in;

uniform sampler2D u_texture;

void main()
{
    color = texture(u_texture, fs_in.texcoord);
}

