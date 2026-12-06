#version 450 core

layout(location = 0) in vec3 position;
layout(location = 3) in mat4 instanceMatrix;

uniform mat4 model;
uniform bool instanced;

out VS_OUT {
	vec3 worldPosition;
} vs_out;

void main()
{
	vec4 worldPosition = model
		* (instanced ? instanceMatrix : mat4(1.0)) * vec4(position, 1.0);
	vs_out.worldPosition = worldPosition.xyz;
	gl_Position = worldPosition;
}
