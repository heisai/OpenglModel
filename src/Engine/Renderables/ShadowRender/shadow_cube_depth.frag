#version 450 core

in GS_OUT {
	vec3 worldPosition;
} fs_in;

uniform vec3 lightPos;
uniform float farPlane;

void main()
{
	gl_FragDepth = length(fs_in.worldPosition - lightPos) / farPlane;
}
