#version 450
#include "_Material.glsl"

layout(set = 0, binding = 0) uniform GlobalUniformBuffer {
	mat4 view;
	mat4 proj;
	mat4 viewproj;
	vec4 ambientColor;
	vec4 sunlightDirection; //w for sun power
	vec4 sunlightColor;
} sceneData;

layout (binding = 1) uniform sampler2D colorMap;
layout (binding = 2) uniform sampler2D normalMaterialMap;
layout (binding = 3) uniform sampler2D positionMap;

layout (location = 0) in vec2 fragUV;

layout (location = 0) out vec4 outColor;

void main()
{
        //get the values
    vec3 color = texture(colorMap, fragUV).rgb;
    vec3 normal = texture(normalMaterialMap, fragUV).rgb;
    //Material material = sceneData.materials[floor(texture(normalMaterialMap, fragUV).a)];
    vec3 position = texture(positionMap, fragUV).rgb;

        //calculate
    float lightValue = max(dot(normal, sceneData.sunlightDirection.xyz), 0.1f);

	vec3 ambient = color *  sceneData.ambientColor.xyz;

	outColor = vec4(color * lightValue *  sceneData.sunlightColor.w + ambient , 1.0f);
}