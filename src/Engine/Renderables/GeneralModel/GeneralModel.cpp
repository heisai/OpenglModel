#include "GeneralModel.h"
#include <span>

namespace {
	constexpr float    kOutlineScale  = 1.025f;
	constexpr float    kTimeScale     = 500.0f;
	constexpr GLsizei  kVertexStride  = static_cast<GLsizei>(sizeof(Vertex));
	const GLintptr     kNormalOffset  = static_cast<GLintptr>(offsetof(Vertex, normal));
}
/// <summary>
/// 构造通用模型并准备选中轮廓渲染资源。
/// </summary>
// 轮廓着色器用于绘制选中模型的外沿。
// 计时器为模型动画效果提供运行时间。
GeneralModel::GeneralModel(OperatorAction type, std::shared_ptr<Shader> shader /*= nullptr*/):
	GraphicsEngine(type,shader)
{
	stencil_shader_ = std::make_unique<Shader>("stencil_vertex.vs", "stencil_fragment.fs", "GeneralModel");
	elapsed_timer.start();
}

/// <summary>
/// 绘制网格主体，并将模型标记写入模板缓冲区。
///
/// 使用当前视图、投影和模型矩阵设置主体着色器。
///
/// 将相机世界坐标和材质光照参数传入着色器。
/// 将计时器产生的时间值用于连续动画效果。
/// 根据网格索引数据绘制主体三角形。
/// 选中模型时绘制放大后的轮廓。
/// 轮廓绘制期间关闭深度测试以避免主体遮挡外沿。
/// 使用模板测试限制轮廓只显示在主体外侧。
///
/// 模型主体绘制时会向模板缓冲区写入标记值。
/// 轮廓模型使用统一缩放比例扩张网格边界。
/// 主体与轮廓共用同一组顶点和索引数据。
/// 轮廓绘制结束后恢复模板写入掩码。
/// 重置模板比较函数以供后续对象正常绘制。
/// 恢复深度测试，避免影响场景中的其他模型。
///
/// 轮廓渲染只在模型被选中时执行。
/// 绘制完成后恢复本函数修改的 OpenGL 状态。
/// </summary>
void GeneralModel::Draw()
{
	glStencilFunc(GL_ALWAYS, 1, 0xFF);
	glStencilMask(0xFF);
	glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
	default_shader_->bind();
	default_shader_->setMat4("view", mvp_data_->view_);
	default_shader_->setMat4("projection", mvp_data_->projection_);
	default_shader_->setMat4("model", mvp_data_->model_);

	// 从视图矩阵的逆矩阵提取相机在世界空间中的位置。
	default_shader_->setVec3("viewPos", glm::vec3(glm::inverse(mvp_data_->view_)[3]));
	// 将材质光照参数传入主体着色器。
	default_shader_->setVec3("material.ambient", 1.2f, 1.0f, 2.0f);
	default_shader_->setVec3("material.diffuse", 0.2f, 0.2f, 0.2f);
	default_shader_->setVec3("material.specular", 0.5f, 0.5f, 0.5f);
	default_shader_->setFloat("material.shininess", 32.0f);

	// 传入运行时间以驱动着色器中的动画效果。
	default_shader_->setFloat("time", static_cast<float>(elapsed_timer.elapsed()) / kTimeScale);
	default_shader_->setBool("geom_flag", mvp_data_->blasting_flag_);
	glBindVertexArray(mesh_data_->vao_);
	// 根据索引缓冲区提交模型主体网格。
	glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh_data_->data_.indices.size()), GL_UNSIGNED_INT, nullptr);

	// 模板测试确保轮廓仅绘制在主体轮廓之外。
	if (selected_) [[unlikely]]
	{
		glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
		glStencilMask(0x00);
		glDisable(GL_DEPTH_TEST);
		stencil_shader_->bind();
		const glm::mat4 scaledModel = glm::scale(mvp_data_->model_, glm::vec3(kOutlineScale));
		stencil_shader_->setMat4("view", mvp_data_->view_);
		stencil_shader_->setMat4("projection", mvp_data_->projection_);
		stencil_shader_->setMat4("model", scaledModel);
		glBindVertexArray(mesh_data_->vao_);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh_data_->data_.indices.size()), GL_UNSIGNED_INT, nullptr);
	}
	glStencilMask(0xFF);
	glStencilFunc(GL_ALWAYS, 0, 0xFF);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
	glEnable(GL_DEPTH_TEST);
}

void GeneralModel::InitBufferData()
{
	// 编译并链接主体着色器程序。
	if (default_shader_) [[likely]]
	{
		default_shader_->CreatProgram();
	}
	if (stencil_shader_) [[likely]]
	{
		stencil_shader_->CreatProgram();
	}

	// 创建并绑定模型顶点数组对象。
	glGenVertexArrays(1, &mesh_data_->vao_);
	glBindVertexArray(mesh_data_->vao_);

	// 创建顶点缓冲区并上传模型顶点数据。
	glGenBuffers(1, &mesh_data_->vbo_);
	glBindBuffer(GL_ARRAY_BUFFER, mesh_data_->vbo_);
	{
		const std::span vertSpan{ mesh_data_->data_.vertices };
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertSpan.size_bytes()), vertSpan.data(), GL_STATIC_DRAW);
	}

	glGenBuffers(1, &mesh_data_->ebo_);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh_data_->ebo_);
	{
		const std::span idxSpan{ mesh_data_->data_.indices };
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idxSpan.size_bytes()), idxSpan.data(), GL_STATIC_DRAW);
	}

	// 配置顶点位置属性，步长由 Vertex 结构决定。
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, kVertexStride, nullptr);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, kVertexStride, reinterpret_cast<const void*>(kNormalOffset));
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, kVertexStride, reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));
	glEnableVertexAttribArray(2);
}


