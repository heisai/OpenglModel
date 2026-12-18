#pragma once

#include "ShadowBase.h"
class SpotShadow final : public ShadowBase
{
public:
    explicit SpotShadow() = default;
    ~SpotShadow() override = default;
	virtual bool prepare(const Lighting::LightState& state) override;
	virtual bool isReady() const override;
	virtual GLuint framebuffer() const override;
	virtual GLuint depthTexture() const override;
	virtual void draw(const ShadowDepthGeometry& geometry) override;
	virtual void bindDepthTexture(GLenum textureUnit) override;
	virtual void releaseGL() override;
	virtual ShaderPtr getShader() const override;
	//应用阴影到默认着色器
	virtual void applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit) override;

protected:
	bool onInitialize(int width, int height) override;

private:
    GLuint m_fbo = 0;
    GLuint m_depthTexture = 0;
    int m_width = 2048;
    int m_height = 2048;
    glm::mat4 light_view_projection_{1.0f};
    ShaderPtr m_shadowShader;

};