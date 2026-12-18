#pragma once

#include "ShadowBase.h"

class PointShadow final : public ShadowBase
{
public:
	explicit PointShadow() = default;
	~PointShadow() override;

	bool prepare(const Lighting::LightState& state) override;
	bool isReady() const override;
	GLuint framebuffer() const override;
	GLuint depthTexture() const override;
	void draw(const ShadowDepthGeometry& geometry) override;
	void bindDepthTexture(GLenum textureUnit) override;
	void releaseGL() override;
	ShaderPtr getShader() const override;
	void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit) override;

protected:
	bool onInitialize(int width, int height) override;

private:
	// 点光源阴影使用的立方体贴图帧缓冲和纹理
	std::shared_ptr<Shader> cube_shader_;
	//帧缓冲对象，用于渲染立方体贴图的深度信息
	GLuint cube_fbo_{ 0 };
	//立方体贴图纹理对象，用于存储点光源的深度信息
	GLuint cube_texture_{ 0 };
	//纹理像素宽度和高度
	int width_ = 2048;
	int height_ = 2048;
	//六个方向光的投影矩阵
	std::array<glm::mat4, 6> light_view_projection_{};
	//近平面和远平面距离，用于计算透视投影矩阵
	GLfloat near_plane_ = 0.1f;
	GLfloat far_plane_ = 45.0f;
	//点光源位置
	glm::vec3 light_position_{0.0f};
};
