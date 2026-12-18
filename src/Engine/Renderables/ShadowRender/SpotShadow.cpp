#include"SpotShadow.h"

#include <QDebug>
#include <QOpenGLContext>
#include <cmath>

bool SpotShadow::onInitialize(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        qWarning() << "SpotShadow: shadow map dimensions must be positive";
        return false;
    }

    m_width = width;
    m_height = height;

    m_shadowShader = std::make_shared<Shader>(
        "shadow_depth.vert", "shadow_depth.frag", "ShadowRender");
    m_shadowShader->CreatProgram();
    GLint link_status = GL_FALSE;
    if (m_shadowShader->ShaderPromger != 0)
    {
        glGetProgramiv(m_shadowShader->ShaderPromger, GL_LINK_STATUS, &link_status);
    }
    if (m_shadowShader->ShaderPromger == 0 || link_status != GL_TRUE)
    {
        qWarning() << "SpotShadow: depth shader program failed to link";
        return false;
    }

    // 记录原有绑定，初始化结束后恢复
    GLint previous_draw_framebuffer = 0;
    GLint previous_read_framebuffer = 0;
    GLint previous_texture = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw_framebuffer);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_framebuffer);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_texture);

    //创建帧缓冲对象
    glGenFramebuffers(1,&m_fbo);
    //创建深度纹理
    glGenTextures(1, &m_depthTexture);
    glBindTexture(GL_TEXTURE_2D, m_depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, m_width, m_height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    // 必须先绑定帧缓冲，再挂载深度纹理并设置读写缓冲
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    //检查帧缓冲是否完整
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previous_draw_framebuffer));
    glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_framebuffer));
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
    if (!complete)
    {
        qWarning() << "SpotShadow: framebuffer is not complete";
        releaseGL();
        return false;
    }

    return true;
}

bool SpotShadow::prepare(const Lighting::LightState &state)
{
    if (state.lights.empty() || !state.lights.front().enabled)
    {
        return false;
    }

    const auto& parameters = state.lights.front().parameters;
    const auto* spot = std::get_if<Lighting::SpotLight>(&parameters);
    if (!spot)
    {
        return false;
    }

    const float direction_length_squared = glm::dot(spot->direction, spot->direction);
    if (!Utils::isFinite(spot->position) || !Utils::isFinite(spot->direction) ||
        !std::isfinite(direction_length_squared) || direction_length_squared < 1e-8f ||
        !Utils::isFinite(spot->outerAngleDegrees) ||
        spot->outerAngleDegrees <= 0.0f || spot->outerAngleDegrees >= 90.0f)
    {
        qWarning() << "SpotShadow: invalid spotlight parameters";
        return false;
    }

    const glm::vec3 direction = glm::normalize(spot->direction);
    const glm::vec3 up = std::abs(direction.y) > 0.99f
        ? glm::vec3(0.0f, 0.0f, 1.0f)
        : glm::vec3(0.0f, 1.0f, 0.0f);
    constexpr float near_plane = 0.1f;
    constexpr float far_plane = 100.0f;
    const float aspect = static_cast<float>(m_width) / static_cast<float>(m_height);
    const glm::mat4 projection = glm::perspective(
        glm::radians(2.0f * spot->outerAngleDegrees), aspect, near_plane, far_plane);
    const glm::mat4 view = glm::lookAt(
        spot->position, spot->position + direction, up);
    light_view_projection_ = projection * view;
    return Utils::isFinite(light_view_projection_);
}
    
bool SpotShadow::isReady() const
{
    return m_fbo != 0 && m_depthTexture != 0 &&
        m_shadowShader && m_shadowShader->ShaderPromger != 0;
}

GLuint SpotShadow::framebuffer() const
{
    return m_fbo;
}

GLuint SpotShadow::depthTexture() const
{
    return m_depthTexture;
}

void SpotShadow::draw(const ShadowDepthGeometry &geometry)
{
    if(!isReady() || geometry.vao == 0 || !Utils::isFinite(light_view_projection_) 
        ||!Utils::isFinite(geometry.model))
    {
        return;
    }
    m_shadowShader->bind();
    m_shadowShader->setMat4("lightSpaceMatrix", light_view_projection_);
    m_shadowShader->setMat4("model", geometry.model);
    m_shadowShader->setBool("instanced", geometry.instanceCount > 0);

    glBindVertexArray(geometry.vao);
    if(geometry.instanceCount > 0)
    {
        glDrawElementsInstanced(GL_TRIANGLES, geometry.indexCount, GL_UNSIGNED_INT, 0, geometry.instanceCount);
    }
    else if(geometry.indexCount == 0)
    {
        glDrawArrays(GL_TRIANGLES, 0, geometry.vertexCount);
    }
    else
    {
        glDrawElements(GL_TRIANGLES, geometry.indexCount, GL_UNSIGNED_INT, 0);
    }
    glBindVertexArray(0);

}

void SpotShadow::bindDepthTexture(GLenum textureUnit)
{
    if (!isReady())
    {
        qWarning() << "SpotShadow: cannot bind an uninitialized depth texture";
        return;
    }

    GLint previous_active_texture = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previous_active_texture);
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, m_depthTexture);
    glActiveTexture(static_cast<GLenum>(previous_active_texture));
}

void SpotShadow::releaseGL()
{
    if (!QOpenGLContext::currentContext())
    {
        return;
    }

    if(m_depthTexture)
    {
        glDeleteTextures(1, &m_depthTexture);
        m_depthTexture = 0;
    }
    if(m_fbo)
    {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

ShaderPtr SpotShadow::getShader() const
{
    return m_shadowShader;
}

void SpotShadow::applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit)
{
    if(shader && isReady())
    {
        shader->setBool("shadowEnabled", true);
        shader->setBool("pointShadowEnabled", false);
        shader->SetInt("shadowMap", static_cast<GLint>(textureUnit - GL_TEXTURE0));
        shader->setMat4("lightSpaceMatrix", light_view_projection_);

        bindDepthTexture(textureUnit);
    }
   
}
