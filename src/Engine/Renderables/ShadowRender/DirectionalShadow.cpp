#include "DirectionalShadow.h"

#include <QDebug>
#include <QOpenGLContext>
#include <cmath>

namespace
{
bool finiteVector(const glm::vec3& value)
{
	return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

bool finiteMatrix(const glm::mat4& matrix)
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

DirectionalShadow::DirectionalShadow(std::shared_ptr<Shader> depthShader)
	: depth_shader_(std::move(depthShader))
{
}

DirectionalShadow::~DirectionalShadow()
{
	releaseGL();
}

bool DirectionalShadow::initialize(int width, int height)
{
	if (!QOpenGLContext::currentContext() || !initializeOpenGLFunctions())
	{
		qWarning() << "DirectionalShadow: failed to initialize OpenGL functions";
		return false;
	}

	width_ = width;
	height_ = height;

	if (!depth_shader_)
	{
		depth_shader_ = std::make_shared<Shader>(
			"shadow_depth.vert", "shadow_depth.frag", "ShadowRender");
	}
	if (depth_shader_->ShaderPromger == 0)
	{
		depth_shader_->CreatProgram();
	}
	if (depth_shader_->ShaderPromger == 0)
	{
		qWarning() << "DirectionalShadow: depth shader program creation failed";
		return false;
	}

	GLint previousDrawFramebuffer = 0;
	GLint previousReadFramebuffer = 0;
	GLint previousTexture = 0;
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

	glGenFramebuffers(1, &depth_fbo_);
	glGenTextures(1, &depth_texture_);
	glBindTexture(GL_TEXTURE_2D, depth_texture_);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width_, height_, 0,
		GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	const GLfloat borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	glBindFramebuffer(GL_FRAMEBUFFER, depth_fbo_);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_texture_, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));
	glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previousReadFramebuffer));
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
	if (!complete)
	{
		qWarning() << "DirectionalShadow: framebuffer is not complete";
		releaseGL();
		return false;
	}

	return true;
}

bool DirectionalShadow::prepare(const Lighting::LightState& state)
{
	if (state.lights.empty() || !state.lights.front().enabled)
	{
		return false;
	}

	const auto& parameters = state.lights.front().parameters;
	glm::vec3 direction(0.0f);
	glm::vec3 eye(0.0f);
	glm::mat4 projection(1.0f);
	constexpr float extent = 10.0f;
	constexpr float nearPlane = 0.1f;
	constexpr float farPlane = 40.0f;

	if (const auto* directional = std::get_if<Lighting::DirectionalLight>(&parameters))
	{
		direction = directional->direction;
		projection = glm::ortho(-extent, extent, -extent, extent, nearPlane, farPlane);
	}
	else if (const auto* spot = std::get_if<Lighting::SpotLight>(&parameters))
	{
		direction = spot->direction;
		eye = spot->position;
		if (!finiteVector(eye) || !std::isfinite(spot->outerAngleDegrees) ||
			spot->outerAngleDegrees <= 0.0f || spot->outerAngleDegrees >= 90.0f)
		{
			qWarning() << "DirectionalShadow: invalid spot light shadow parameters";
			return false;
		}
		projection = glm::perspective(glm::radians(2.0f * spot->outerAngleDegrees), 1.0f,
			nearPlane, farPlane);
	}
	else
	{
		static bool warnedPointLight = false;
		if (!warnedPointLight)
		{
			qWarning() << "DirectionalShadow: point-light shadows require a depth cubemap";
			warnedPointLight = true;
		}
		return false;
	}

	const float directionLengthSquared = glm::dot(direction, direction);
	if (!finiteVector(direction) || !std::isfinite(directionLengthSquared) ||
		directionLengthSquared < 1e-8f)
	{
		qWarning() << "DirectionalShadow: invalid shadow light direction";
		return false;
	}

	direction = glm::normalize(direction);
	if (std::holds_alternative<Lighting::DirectionalLight>(parameters))
	{
		eye = -direction * 20.0f;
	}

	const glm::vec3 up = std::abs(direction.y) > 0.99f
		? glm::vec3(0.0f, 0.0f, 1.0f)
		: glm::vec3(0.0f, 1.0f, 0.0f);
	light_view_projection_ = projection * glm::lookAt(eye, eye + direction, up);
	return finiteMatrix(light_view_projection_);
}

bool DirectionalShadow::isReady() const
{
	return depth_fbo_ != 0 && depth_texture_ != 0 &&
		depth_shader_ && depth_shader_->ShaderPromger != 0;
}

void DirectionalShadow::draw(const ShadowDepthGeometry& geometry)
{
	if (!isReady() || geometry.vao == 0 ||
		!finiteMatrix(light_view_projection_) || !finiteMatrix(geometry.model))
	{
		return;
	}

	depth_shader_->bind();
	depth_shader_->setMat4("lightSpaceMatrix", light_view_projection_);
	depth_shader_->setMat4("model", geometry.model);
	depth_shader_->setBool("instanced", geometry.instanceCount > 0);

	glBindVertexArray(geometry.vao);
	if (geometry.instanceCount > 0)
	{
		glDrawElementsInstanced(GL_TRIANGLES, geometry.indexCount, GL_UNSIGNED_INT, nullptr,
			geometry.instanceCount);
	}
	else if (geometry.indexCount == 0)
	{
		glDrawArrays(GL_TRIANGLES, 0, geometry.vertexCount);
	}
	else
	{
		glDrawElements(GL_TRIANGLES, geometry.indexCount, GL_UNSIGNED_INT, nullptr);
	}
	glBindVertexArray(0);
}


void DirectionalShadow::bindDepthTexture(GLenum textureUnit)
{
	if (!isReady())
	{
		qWarning() << "DirectionalShadow: cannot bind an uninitialized depth texture";
		return;
	}

	GLint previousActiveTexture = 0;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
	glActiveTexture(textureUnit);
	glBindTexture(GL_TEXTURE_2D, depth_texture_);
	glActiveTexture(static_cast<GLenum>(previousActiveTexture));
}

void DirectionalShadow::releaseGL()
{
	if (!QOpenGLContext::currentContext())
	{
		return;
	}
	if (depth_fbo_ != 0)
	{
		glDeleteFramebuffers(1, &depth_fbo_);
		depth_fbo_ = 0;
	}
	if (depth_texture_ != 0)
	{
		glDeleteTextures(1, &depth_texture_);
		depth_texture_ = 0;
	}
}

void DirectionalShadow::applyShadowToShader(const std::shared_ptr<Shader> &	shader, GLenum textureUnit)
{
	if (!shader || !isReady())
	{
		return;
	}

	shader->setBool("shadowEnabled", true);
	shader->setBool("pointShadowEnabled", false);
	shader->SetInt("shadowMap", static_cast<GLint>(textureUnit - GL_TEXTURE0));
	shader->setMat4("lightSpaceMatrix", light_view_projection_);
	bindDepthTexture(textureUnit);
}
