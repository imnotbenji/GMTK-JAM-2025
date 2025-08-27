out VS_OUT
{
    vec2 texcoord;
} vs_out;

void main()
{
	vec4 vertices[4] = vec4[4](
        vec4(-1, -1, 0, 1),
        vec4( 1, -1, 0, 1),
        vec4(-1,  1, 0, 1),
        vec4( 1,  1, 0, 1)
    );

	vec2 texcoord[4] = vec2[4](
        vec2(0, 0),
        vec2(1, 0),
        vec2(0, 1),
        vec2(1, 1)
    );

	gl_Position     = vertices[gl_VertexID];
	vs_out.texcoord = texcoord[gl_VertexID];
}

