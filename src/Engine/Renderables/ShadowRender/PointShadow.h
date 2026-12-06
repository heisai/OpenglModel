#pragma once

#include "ShadowBase.h"

class PointShadow final : public ShadowBase
{
public:
	explicit PointShadow(std::shared_ptr<Shader> depthShader);
	~PointShadow() override;

	bool initialize(int width, int height) override;
	bool prepare(const Lighting::LightState& state) override;
	bool isReady() const override;
	GLuint framebuffer() const override;
	GLuint depthTexture() const override;
	void draw(const ShadowDepthGeometry& geometry) override;
	void bindDepthTexture(GLenum textureUnit) override;
	void releaseGL() override;
	ShaderPtr getShader() const override;
	void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit) override;
private:
	std::shared_ptr<Shader> cube_shader_;
	GLuint cube_fbo_{ 0 };
	GLuint cube_texture_{ 0 };
	int width_ = 2048;
	int height_ = 2048;
	std::array<glm::mat4, 6> light_view_projection_{};
	GLfloat near_plane_ = 0.1f;
	GLfloat far_plane_ = 45.0f;
	glm::vec3 light_position_{0.0f};
};
