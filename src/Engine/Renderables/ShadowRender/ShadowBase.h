#pragma once

#include "../Graphics.h"
#include "../../Render/LightConfig.h"

struct ShadowDepthGeometry
{
	GLuint vao = 0;
	GLsizei vertexCount = 0;
	GLsizei indexCount = 0;
	GLsizei instanceCount = 0;
	glm::mat4 model{1.0f};
};

class ShadowBase : protected QOpenGLFunctions_4_5_Core
{
public:
	virtual ~ShadowBase() = default;

	// 非虚接口：统一检查 GL 上下文并初始化函数表，再交给子类创建资源
	bool initialize(int width, int height);
	virtual bool prepare(const Lighting::LightState& state) = 0;
	virtual bool isReady() const = 0;
	virtual GLuint framebuffer() const = 0;
	virtual GLuint depthTexture() const = 0;
	virtual void draw(const ShadowDepthGeometry& geometry) = 0;
	virtual void bindDepthTexture(GLenum textureUnit) = 0;
	virtual void releaseGL() = 0;
	virtual ShaderPtr getShader() const = 0;
	//应用阴影到默认着色器
	virtual void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit) = 0;

protected:
	// 子类在此创建各自的 FBO、纹理和着色器，调用时 GL 函数表已可用
	virtual bool onInitialize(int width, int height) = 0;
};
