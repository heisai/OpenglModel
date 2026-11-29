#version 450 core
// 项目的着色器加载器会在编译前展开公共光照代码。
#include "../common/scene_lighting.glsl"

out vec4 FragColor;
in VS_OUT {
	vec3 FragPos;
	vec3 Normal;
	vec2 TexCoords;
} fs_in;
uniform sampler2D floorTexture;
uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;
uniform bool shadowEnabled;
uniform bool gamma;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;

float calculateShadow(vec3 worldPosition, vec3 normal, vec3 toLight)
{
	vec4 lightClipPosition = lightSpaceMatrix * vec4(worldPosition, 1.0);
	if (lightClipPosition.w <= 0.0)
		return 0.0;

	vec3 lightNdc = lightClipPosition.xyz / lightClipPosition.w;
	vec3 shadowCoordinate = lightNdc * 0.5 + 0.5;
	if (any(lessThan(shadowCoordinate, vec3(0.0))) ||
		any(greaterThan(shadowCoordinate, vec3(1.0))))
		return 0.0;

	//（阴影失真）阴影偏移
	float bias = max(0.002 * (1.0 - dot(normal, toLight)), 0.0005);
	//PCF 
	vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
	float shadow = 0.0;
	for (int x = -1; x <= 1; ++x)
	{
		for (int y = -1; y <= 1; ++y)
		{
			float closestDepth = texture(shadowMap, shadowCoordinate.xy + vec2(x, y) * texelSize).r;
			shadow += shadowCoordinate.z - bias > closestDepth ? 1.0 : 0.0;
		}
	}
	return shadow / 9.0;
}

void main()
{
	vec3 baseColor = texture(floorTexture, fs_in.TexCoords).rgb;
	vec3 normal = normalize(fs_in.Normal);
	vec3 color = vec3(0.0);
	for (int i = 0; i < lightCount; ++i)
	{
		vec3 toLight = lightDirection(lights[i], fs_in.FragPos);
		vec3 contribution = evaluateLight(lights[i], fs_in.FragPos, normal,
										  baseColor, baseColor, vec3(1.0), 64.0, true);
		if (i == 0 && shadowEnabled)
		{
			float shadow = calculateShadow(fs_in.FragPos, normal, toLight);
			vec3 ambient = lights[i].La * baseColor * lightFactor(lights[i], fs_in.FragPos, toLight);
			contribution = ambient + (contribution - ambient) * (1.0 - shadow);
		}
		color += contribution;
	}
	if (gamma) color = pow(color, vec3(1.0 / 2.2));
	// 按到相机的距离雾化到背景色，隐藏地板边缘，形成自然地平线。
	float fog = smoothstep(fogStart, fogEnd, distance(viewPos, fs_in.FragPos));
	FragColor = vec4(mix(color, fogColor, fog), 1.0);
}