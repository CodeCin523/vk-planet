#version 450
#extension GL_EXT_buffer_reference : require

//in
layout(set = 0, binding = 0) uniform  SceneData{   
	mat4 view;
	mat4 proj;
	mat4 viewproj;
	vec4 ambientColor;
	vec4 sunlightDirection; //w for sun power
	vec4 sunlightColor;
} sceneData;

layout( push_constant ) uniform constants   //push constants block
{
	mat4 render_matrix;
	int info1;
    int info2;
} PushConstants;

//out
layout (location = 0) out vec3 outColor;

const vec3 vertices[8] = {
    {0.0f, 0.0f, 0.0f}, // Vertex 0
    {1.0f, 0.0f, 0.0f}, // Vertex 1
    {1.0f, 1.0f, 0.0f}, // Vertex 2
    {0.0f, 1.0f, 0.0f}, // Vertex 3
    {0.0f, 0.0f, 1.0f}, // Vertex 4
    {1.0f, 0.0f, 1.0f}, // Vertex 5
    {1.0f, 1.0f, 1.0f}, // Vertex 6
    {0.0f, 1.0f, 1.0f}  // Vertex 7
};
const int edges[24] = {
    0, 1, // Edge from Vertex 0 to Vertex 1
    1, 2, // Edge from Vertex 1 to Vertex 2
    2, 3, // Edge from Vertex 2 to Vertex 3
    3, 0, // Edge from Vertex 3 to Vertex 0
    4, 5, // Edge from Vertex 4 to Vertex 5
    5, 6, // Edge from Vertex 5 to Vertex 6
    6, 7, // Edge from Vertex 6 to Vertex 7
    7, 4, // Edge from Vertex 7 to Vertex 4
    0, 4, // Edge from Vertex 0 to Vertex 4
    1, 5, // Edge from Vertex 1 to Vertex 5
    2, 6, // Edge from Vertex 2 to Vertex 6
    3, 7  // Edge from Vertex 3 to Vertex 7
};
const vec3 colors[9] = {
    {1.0, 0.0, 0.0},   // Red
    {0.0, 1.0, 0.0},   // Green
    {0.0, 0.0, 1.0},   // Blue
    {1.0, 1.0, 0.0},   // Yellow
    {1.0, 0.65, 0.0},  // Orange
    {0.5, 0.0, 0.5},   // Purple
    {0.0, 1.0, 1.0},   // Cyan
    {1.0, 0.75, 0.8},  // Pink
    {0.5, 0.5, 0.5}    // Gray
};
void main()
{
//get info
	vec4 position = vec4(vertices[edges[gl_VertexIndex]] * PushConstants.info2, 1.0f);

	gl_Position = sceneData.viewproj * PushConstants.render_matrix * position;

//send info
	outColor = colors[PushConstants.info1];
}