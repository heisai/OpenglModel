#include "GridVerticeData.h"

MeshData GridVerticeData::GetModelDatas()
{
	MeshData data;
	data.vertices = GenerateGridVertices();
	data.model_name_ = TR("floor").toStdString();
	return data;
}

std::vector<Vertex> GridVerticeData::GenerateGridVertices()
{
	const glm::vec3 normal(0.0f, 1.0f, 0.0f);
	const auto makeVertex = [&normal](const glm::vec3& position, const glm::vec2& texCoord)
	{
		Vertex vertex{};
		vertex.position = position;
		vertex.normal = normal;
		vertex.texCoord = texCoord;
		return vertex;
	};

	// 地板足够大，远端由着色器雾化到背景色，视觉上延伸到地平线；纹理密度保持每 2 个单位重复一次。
	constexpr float half = 100.0f;
	constexpr float repeat = half / 2.0f;
	return {
		makeVertex(glm::vec3(half, -0.5f, half), glm::vec2(repeat, -repeat)),
		makeVertex(glm::vec3(-half, -0.5f, half), glm::vec2(-repeat, -repeat)),
		makeVertex(glm::vec3(-half, -0.5f, -half), glm::vec2(-repeat, repeat)),
		makeVertex(glm::vec3(half, -0.5f, half), glm::vec2(repeat, -repeat)),
		makeVertex(glm::vec3(-half, -0.5f, -half), glm::vec2(-repeat, repeat)),
		makeVertex(glm::vec3(half, -0.5f, -half), glm::vec2(repeat, repeat))
	};
}
