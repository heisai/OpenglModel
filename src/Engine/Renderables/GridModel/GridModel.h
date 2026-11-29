#pragma once
#include"../Graphics.h"
#include"../../Render/Texture2D.h"

// 视口背景色（仿 Blender 中性灰）；地板远处雾化到同一颜色，使地面自然融入地平线。
inline const glm::vec3 kViewportBackgroundColor{0.32f, 0.32f, 0.32f};

class GridModel : public GraphicsEngine
{
public:
	explicit GridModel(OperatorAction type, std::shared_ptr<Shader> shader = nullptr);
	void Draw() override;
	void InitBufferData() override;
private:
	Texture2D floor_texture_;
	Texture2D floor_texture_gamma_corrected_;
	bool gamma_enabled_;
};

