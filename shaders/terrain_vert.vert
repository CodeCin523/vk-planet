#version 450
#extension GL_EXT_buffer_reference : require

#include "_Vertex.glsl"

//in
layout(set = 0, binding = 0) uniform  SceneData{   
	mat4 view;
	mat4 proj;
	mat4 viewproj;
	vec4 ambientColor;
	vec4 sunlightDirection; //w for sun power
	vec4 sunlightColor;
} sceneData;

layout(buffer_reference, std430) readonly buffer VertexBuffer{ 
	Vertex vertices[];
};

layout( push_constant ) uniform constants   //push constants block
{
	mat4 render_matrix;
	VertexBuffer vertexBuffer;
} PushConstants;

//out
layout (location = 0) out vec3 outColor;
//layout (location = 1) out vec2 inUV;
layout (location = 1) out vec3 outNormal;
layout (location = 2) out vec3 outPosition;

const vec3 color = vec3(1,1,1);
void main()
{
//get info
	Vertex chunkPos = 
    Vertex v = PushConstants.vertexBuffer.vertices[gl_VertexIndex-1];
	vec4 position = vec4(v.position, 1.0f);

	gl_Position = sceneData.viewproj * PushConstants.render_matrix * position;

//send info
	outColor = color.xyz; //* materialData.colorFactors.xyz;	
	//outUV.x = v.uv_x;
	//outUV.y = v.uv_y;
    outNormal = (PushConstants.render_matrix * vec4(v.normal, 0.f)).xyz;
    outPosition = v.position;
}