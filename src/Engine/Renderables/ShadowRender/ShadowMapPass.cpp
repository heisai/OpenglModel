#include "ShadowMapPass.h"
#include "DirectionalShadow.h"
#include <QDebug>
#include <QOpenGLContext>
#include "PointShadow.h"

ShadowMapPass::ShadowMapPass(OperatorAction type, std::shared_ptr<Shader> shader)
	: GraphicsEngine(type, shader)
{
	if (!default_shader_)
	{
		default_shader_ = std::make_shared<Shader>("shadow_depth.vert", "shadow_depth.frag", "ShadowRender");
	}
	//注册各类光源的阴影实现
	shadow_map_[Lighting::LightType::Directional] = std::make_unique<DirectionalShadow>(default_shader_);
	shadow_map_[Lighting::LightType::Point] = std::make_unique<PointShadow>(default_shader_);
	m_Width = 2048;
	m_Height = 2048;
	// 设置默认阴影贴图的宽高
	active_shadow_ = shadow_map_[Lighting::LightType::Directional].get();
}

ShadowMapPass::ShadowMapPass(OperatorAction type)
	: ShadowMapPass(type, nullptr)
{
}

ShadowMapPass::~ShadowMapPass()
{
	for (auto& [type, shadow] : shadow_map_)
	{
		if (shadow && QOpenGLContext::currentContext())
		{
			shadow->releaseGL();
		}
	}
}

void ShadowMapPass::InitBufferData()
{
	for (auto& [type, shadow] : shadow_map_)
	{
		if (!shadow || shadow->isReady())
		{
			LogInfo("ShadowMapPass: shadow implementation for light type " + std::to_string(static_cast<int>(type)) + " is null");
			continue;
		}
		if (!shadow->initialize(m_Width, m_Height))
		{
			LogInfo("ShadowMapPass: failed to initialize the shadow implementation for light type " + std::to_string(static_cast<int>(type)));
		}
	}
}

void ShadowMapPass::Draw()
{
	if (!isReady() || !caster_mvp_data_ || !caster_mesh_)
	{
		return;
	}

	const ShadowDepthGeometry geometry{
		caster_mesh_->vao_,
		static_cast<GLsizei>(caster_mesh_->data_.vertices.size()),
		static_cast<GLsizei>(caster_mesh_->data_.indices.size()),
		static_cast<GLsizei>(instances_count_),
		caster_mvp_data_->model_
	};
	active_shadow_->draw(geometry);
}

void ShadowMapPass::setRenderData(const MeshPtr& render_mesh_data, const MvpDataPtr& render_mvp_data, int instances)
{
	caster_mesh_ = render_mesh_data;
	caster_mvp_data_ = render_mvp_data;
	instances_count_ = instances;
}
bool ShadowMapPass::setLightState(const Lighting::LightState& state)
{
	if(state.lights.empty())
	{
		return false;
	}	
	// 根据同步后的光源参数选择阴影实现；平行光和聚光共用实现。
	const auto& parameters = state.lights.front().parameters;
	const auto key = std::holds_alternative<Lighting::PointLight>(parameters)
		? Lighting::LightType::Point
		: Lighting::LightType::Directional;
	auto active = getActiveShadow(key);
	if (active)
	{
		active_shadow_ = active;
	}
	else
	{
		LogInfo("ShadowMapPass: no shadow implementation for light type " + std::to_string(static_cast<int>(key)));
		return false;
	}
	return isReady() && active_shadow_->prepare(state);
}

bool ShadowMapPass::isReady() const
{
	return active_shadow_ && active_shadow_->isReady();
}

void ShadowMapPass::bindDepthTexture(GLenum textureUnit)
{
	if (!isReady())
	{
		LogInfo("ShadowMapPass: cannot bind an uninitialized depth texture");
		return;
	}
	active_shadow_->bindDepthTexture(textureUnit);
}

void ShadowMapPass::beginRenderPass()
{
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw_fbo_);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_fbo_);
	glGetIntegerv(GL_VIEWPORT, previous_viewport_);
	if (isReady())
	{
		glViewport(0, 0, m_Width, m_Height);
		glBindFramebuffer(GL_FRAMEBUFFER, active_shadow_->framebuffer());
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

void ShadowMapPass::applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit)
{
	if (!shader || !isReady())
	{
		return;
	}
	active_shadow_->applyShadowToShader(shader, textureUnit);
}

ShadowBase* ShadowMapPass::getActiveShadow(const Lighting::LightType &type) const
{
    auto it = shadow_map_.find(type);
    if (it != shadow_map_.end())
    {
        return it->second.get();
    }
    return nullptr;
}


