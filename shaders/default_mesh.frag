#version 450

//in
layout (location = 0) in vec3 inColor;
//layout (location = 1) in vec2 inUV;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec3 inPosition;

//out
layout (location = 0) out vec4 outColor;
layout (location = 1) out vec4 outNormalMaterial;
layout (location = 2) out vec4 outPosition;

void main()
{
//color
    //outColor = inColor * texture(map, inUV);
    outColor = vec4(inColor, 1.0);
//normal and matrix
    outNormalMaterial.xyz = inNormal;
    outNormalMaterial.w = 0;
//position
    outPosition = vec4(inPosition, 1.0f);
}