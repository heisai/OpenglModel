#include"AxisModel.h"
AxisModel::AxisModel(OperatorAction type, std::shared_ptr<Shader> shader /*= nullptr*/):
    GraphicsEngine(type,shader)
{
	
}


void AxisModel::Draw()
{
	if (shown_)
	{
		//if (selected_)
		{
			glStencilFunc(GL_ALWAYS, 1, 0xFF);
			glStencilMask(0xFF);
		}
		default_shader_->bind();
		default_shader_->setMat4("view", mvp_data_->view_);
		default_shader_->setMat4("projection", mvp_data_->projection_);
		default_shader_->setMat4("model", mvp_data_->model_);
		//if (selected_)
		{

			glBindVertexArray(mesh_data_->vao_);
			glDrawArrays(GL_POINTS, 0, 1); // 以单个顶点绘制坐标轴标记。
		}
		glStencilMask(0xFF);
		glStencilFunc(GL_ALWAYS, 0, 0xFF);
		glEnable(GL_DEPTH_TEST);

	}
	


}

void AxisModel::InitBufferData()
{
	
	if (default_shader_)
	{
		default_shader_->CreatProgram();
	}
	// 为坐标轴顶点数据创建顶点数组对象。
	glGenVertexArrays(1, &mesh_data_->vao_);
	// 绑定顶点数组对象以配置顶点缓冲区和属性。
	glBindVertexArray(mesh_data_->vao_);

	// 上传坐标轴顶点数据。
	glGenBuffers(1, &mesh_data_->vbo_);
	glBindBuffer(GL_ARRAY_BUFFER, mesh_data_->vbo_);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh_data_->data_.vertices.size() * sizeof(Vertex)), mesh_data_->data_.vertices.data(), GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)), reinterpret_cast<const void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(0);
}
