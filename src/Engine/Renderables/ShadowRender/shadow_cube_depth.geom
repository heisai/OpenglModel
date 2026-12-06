#version 450 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 18) out;

in VS_OUT {
	vec3 worldPosition;
} gs_in[];

out GS_OUT {
	vec3 worldPosition;
} gs_out;

uniform mat4 shadowMatrices[6];

void main()
{
	for (int face = 0; face < 6; ++face)
	{
		for (int vertex = 0; vertex < 3; ++vertex)
		{
			// EmitVertex() 之后输出变量变为未定义，gl_Layer 必须逐顶点重新写入
			gl_Layer = face;
			gs_out.worldPosition = gs_in[vertex].worldPosition;
			gl_Position = shadowMatrices[face] * vec4(gs_out.worldPosition, 1.0);
			EmitVertex();
		}
		EndPrimitive();
	}
}
