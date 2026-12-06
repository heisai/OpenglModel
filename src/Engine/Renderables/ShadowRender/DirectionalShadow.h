#pragma once

#include "ShadowBase.h"

class DirectionalShadow final : public ShadowBase
{
public:
	explicit DirectionalShadow(std::shared_ptr<Shader> depthShader);
	~DirectionalShadow() override;

	bool initialize(int width, int height) override;
	bool prepare(const Lighting::LightState& state) override;
	bool isReady() const override;
	GLuint framebuffer() const override { return depth_fbo_; }
	GLuint depthTexture() const override { return depth_texture_; }
	void draw(const ShadowDepthGeometry& geometry) override;
	void bindDepthTexture(GLenum textureUnit) override;
	void releaseGL() override;
	ShaderPtr getShader() const override { return depth_shader_; }

	void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit) override;

private:
	std::shared_ptr<Shader> depth_shader_;
	GLuint depth_fbo_ = 0;
	GLuint depth_texture_ = 0;
	int width_ = 2048;
	int height_ = 2048;
	glm::mat4 light_view_projection_{1.0f};
};
