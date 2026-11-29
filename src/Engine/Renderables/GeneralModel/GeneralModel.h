#pragma once
#include"../Graphics.h"
#include"ScreenRenderModel.h"
#include <QElapsedTimer>
class GeneralModel : public GraphicsEngine
{
public:
	explicit GeneralModel(OperatorAction type, std::shared_ptr<Shader> shader = nullptr);
	void Draw() override;
	void InitBufferData() override;
private:
	// 绘制选中模型外扩轮廓时使用的着色器。
	std::unique_ptr<Shader>stencil_shader_;
	QElapsedTimer elapsed_timer;



};
