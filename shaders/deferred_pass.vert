#version 450

layout (location = 0) out vec2 fragUV;

const vec2 UVs[3] = vec2[3](
    vec2(0, 0),
    vec2(2, 0),
    vec2(0, 2)
);

const vec2 Positions[3] = vec2[3](
    vec2(-1,-1),
    vec2( 3,-1),
    vec2(-1, 3)
);

void main()
{
    fragUV = UVs[gl_VertexIndex];
    gl_Position = vec4(Positions[gl_VertexIndex], 0.0, 1.0);
}