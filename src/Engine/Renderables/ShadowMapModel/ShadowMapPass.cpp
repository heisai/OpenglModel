#include "ShadowMapPass.h"
#include <QDebug>
#include <QOpenGLContext>
#include <cmath>

namespace
{
bool finiteMatrix(const glm::mat4 &matrix)
{
	for (int column = 0; column < 4; ++column)
	{
		for (int row = 0; row < 4; ++row)
		{
			if (!std::isfinite(matrix[column][row]))
			{
				return false;
			}
		}
	}
	return true;
}
}

ShadowMapPass::ShadowMapPass(OperatorAction type, std::shared_ptr<Shader> shader)
	: GraphicsEngine(type, shader)
{
	if (!default_shader_)
	{
		default_shader_ = std::make_shared<Shader>("shadow_depth.vert", "shadow_depth.frag", "ShadowMapModel");
	}
	m_Width = 2048;
	m_Height = 2048;
}

ShadowMapPass::ShadowMapPass(OperatorAction type)
	: ShadowMapPass(type, nullptr)
{
}

ShadowMapPass::~ShadowMapPass()
{
	if (QOpenGLContext::currentContext())
	{
		if (depth_fbo != 0)
		{
			glDeleteFramebuffers(1, &depth_fbo);
		}
		if (depth_texture != 0)
		{
			glDeleteTextures(1, &depth_texture);
		}
	}
}

void ShadowMapPass::InitBufferData()
{
	if (isReady())
	{
		return;
	}
	if (!default_shader_)
	{
		default_shader_ = std::make_shared<Shader>("shadow_depth.vert", "shadow_depth.frag", "ShadowMapModel");
	}
	if (default_shader_->ShaderPromger == 0)
	{
		default_shader_->CreatProgram();
	}
	if (default_shader_->ShaderPromger == 0)
	{
		qWarning() << "ShadowMapPass: depth shader program creation failed";
		return;
	}

	glGenFramebuffers(1, &depth_fbo);

	glGenTextures(1, &depth_texture);
	glBindTexture(GL_TEXTURE_2D, depth_texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, m_Width, m_Height, 0,
		GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	// 设置纹理环绕方式为GL_CLAMP_TO_BORDER，防止阴影边缘出现锯齿(过采样)
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	//过滤器设置为GL_CLAMP_TO_BORDER时，纹理坐标超出[0,1]范围时，采样的颜色值为边界颜色值。边界颜色值可以通过glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor)来设置。
	const GLfloat borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	glBindFramebuffer(GL_FRAMEBUFFER, depth_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_texture, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

	if (!complete)
	{
		qWarning() << "ShadowMapPass: framebuffer is not complete";
		glDeleteFramebuffers(1, &depth_fbo);
		glDeleteTextures(1, &depth_texture);
		depth_fbo = 0;
		depth_texture = 0;
	}
}

void ShadowMapPass::Draw()
{
	if (!isReady() || !caster_mvp_data_ || !caster_mesh_ ||
		!finiteMatrix(light_view_projection_) || !finiteMatrix(caster_mvp_data_->model_))
	{
		return;
	}

	default_shader_->bind();
	default_shader_->setMat4("lightSpaceMatrix", light_view_projection_);
	default_shader_->setMat4("model", caster_mvp_data_->model_);

	glBindVertexArray(caster_mesh_->vao_);
	const auto render_indices_size = static_cast<GLsizei>(caster_mesh_->data_.indices.size());
	const auto instance_count = static_cast<GLsizei>(instances_count_);
	const auto vertex_count = static_cast<GLsizei>(caster_mesh_->data_.vertices.size());
	default_shader_->setBool("instanced", instance_count > 0);

	if (instance_count > 0)
	{
		glDrawElementsInstanced(GL_TRIANGLES, render_indices_size, GL_UNSIGNED_INT, nullptr, instance_count);
	}
	else if (render_indices_size == 0)
	{
		glDrawArrays(GL_TRIANGLES, 0, vertex_count);
	}
	else
	{
		glDrawElements(GL_TRIANGLES, render_indices_size, GL_UNSIGNED_INT, nullptr);
	}
	glBindVertexArray(0);
}

void ShadowMapPass::setRenderData(const MeshPtr& render_mesh_data, const MvpDataPtr& render_mvp_data, int instances)
{
	caster_mesh_ = render_mesh_data;
	caster_mvp_data_ = render_mvp_data;
	instances_count_ = instances;
}

void ShadowMapPass::setLightSpaceMatrix(const glm::mat4& matrix)
{
	light_view_projection_ = matrix;
}

const glm::mat4& ShadowMapPass::lightSpaceMatrix() const
{
	return light_view_projection_;
}

bool ShadowMapPass::isReady() const
{
	return depth_fbo != 0 && depth_texture != 0 && default_shader_ && default_shader_->ShaderPromger != 0;
}

void ShadowMapPass::bindDepthTexture(GLenum textureUnit)
{
	if (!isReady())
	{
		qWarning() << "ShadowMapPass: cannot bind an uninitialized depth texture";
		return;
	}
	GLint previousActiveTexture = 0;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
	glActiveTexture(textureUnit);
	glBindTexture(GL_TEXTURE_2D, depth_texture);
	glActiveTexture(static_cast<GLenum>(previousActiveTexture));
}

void ShadowMapPass::beginRenderPass()
{
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw_fbo_);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_fbo_);
	glGetIntegerv(GL_VIEWPORT, previous_viewport_);
	if (isReady())
	{
		glViewport(0, 0, m_Width, m_Height);
		glBindFramebuffer(GL_FRAMEBUFFER, depth_fbo);
		glClear(GL_DEPTH_BUFFER_BIT);
	}
}

void ShadowMapPass::endRenderPass()
{
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previous_draw_fbo_));
	glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_fbo_));
	glViewport(previous_viewport_[0], previous_viewport_[1], previous_viewport_[2], previous_viewport_[3]);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}



