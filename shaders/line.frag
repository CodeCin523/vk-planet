#version 450

//in
layout(set = 0, binding = 0) uniform  SceneData{   
	mat4 view;
	mat4 proj;
	mat4 viewproj;
	vec4 ambientColor;
	vec4 sunlightDirection; //w for sun power
	vec4 sunlightColor;
} sceneData;

layout (location = 0) in vec3 inColor;

layout (location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(inColor, 1);
}