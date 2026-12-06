#include "PointShadow.h"

#include <QDebug>
#include <QOpenGLContext>
#include <cmath>

namespace
{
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

PointShadow::PointShadow(std::shared_ptr<Shader> depthShader)
{
	Q_UNUSED(depthShader);
}

bool PointShadow::initialize(int width, int height)
{
    if (!QOpenGLContext::currentContext() || !initializeOpenGLFunctions())
    {
        qWarning() << "PointShadow: failed to initialize OpenGL functions";
        return false;
    }
    if (width <= 0 || height <= 0 || width != height)
    {
        qWarning() << "PointShadow: cubemap face dimensions must be positive and square";
        return false;
    }

    width_ = width;
    height_ = height;
    if (!cube_shader_)
    {
        cube_shader_ = std::make_shared<Shader>(
            "shadow_cube_depth.vert", "shadow_cube_depth.frag",
            "shadow_cube_depth.geom", "ShadowRender");
    }
    if (cube_shader_->vs_sourcecode.empty() || cube_shader_->fs_sourcecode.empty() ||
        cube_shader_->gs_sourcecode.empty())
    {
        qWarning() << "PointShadow: cubemap depth shader files are missing or empty";
        cube_shader_.reset();
        return false;
    }
    if (cube_shader_->ShaderPromger == 0)
    {
        cube_shader_->CreatProgram();
    }
    GLint link_status = GL_FALSE;
    glGetProgramiv(cube_shader_->ShaderPromger, GL_LINK_STATUS, &link_status);
    if (link_status != GL_TRUE)
    {
        qWarning() << "PointShadow: depth shader program failed to link";
        return false;
    }

    GLint previous_draw_framebuffer = 0;
    GLint previous_read_framebuffer = 0;
    GLint previous_cube_texture = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw_framebuffer);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_framebuffer);
    glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &previous_cube_texture);

    glGenFramebuffers(1, &cube_fbo_);
    glGenTextures(1, &cube_texture_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube_texture_);
    for (int face = 0; face < 6; ++face)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT24,
            width_, height_, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, cube_fbo_);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, cube_texture_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    const bool complete = glCheckNamedFramebufferStatus(cube_fbo_, GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previous_draw_framebuffer));
    glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_framebuffer));
    glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(previous_cube_texture));
    if (!complete)
    {
        qWarning() << "PointShadow: framebuffer is incomplete";
        releaseGL();
        return false;
    }
    return true;
}

bool PointShadow::prepare(const Lighting::LightState &state)
{
    if (state.lights.empty() || !state.lights.front().enabled)
    {
        return false;
    }
    const auto* point = std::get_if<Lighting::PointLight>(&state.lights.front().parameters);
    if (!point ||
        !std::isfinite(point->position.x) ||
        !std::isfinite(point->position.y) ||
        !std::isfinite(point->position.z))
    {
        qWarning() << "PointShadow: invalid point light parameters";
        return false;
    }

    light_position_ = point->position;
    const glm::mat4 projection = glm::perspective(
        glm::radians(90.0f), 1.0f, near_plane_, far_plane_);
    const glm::vec3 directions[] = {
        { 1.0f,  0.0f,  0.0f},
        {-1.0f,  0.0f,  0.0f},
        { 0.0f,  1.0f,  0.0f},
        { 0.0f, -1.0f,  0.0f},
        { 0.0f,  0.0f,  1.0f},
        { 0.0f,  0.0f, -1.0f}
    };
    const glm::vec3 up_vectors[] = {
        {0.0f, -1.0f,  0.0f},
        {0.0f, -1.0f,  0.0f},
        {0.0f,  0.0f,  1.0f},
        {0.0f,  0.0f, -1.0f},
        {0.0f, -1.0f,  0.0f},
        {0.0f, -1.0f,  0.0f}
    };
    for (std::size_t face = 0; face < light_view_projection_.size(); ++face)
    {
        light_view_projection_[face] = projection * glm::lookAt(
            light_position_, light_position_ + directions[face], up_vectors[face]);
        if (!finiteMatrix(light_view_projection_[face]))
        {
            qWarning() << "PointShadow: failed to calculate a finite cubemap matrix";
            return false;
        }
    }

    return isReady();
}

PointShadow::~PointShadow()
{
    releaseGL();
}

bool PointShadow::isReady() const
{
    return cube_fbo_ != 0 && cube_texture_ != 0 &&
        cube_shader_ && cube_shader_->ShaderPromger != 0;
}

GLuint PointShadow::framebuffer() const
{
    return cube_fbo_;
}

GLuint PointShadow::depthTexture() const
{
    return cube_texture_;
}

void PointShadow::draw(const ShadowDepthGeometry &geometry)
{
    if (!isReady() || geometry.vao == 0)
    {
        return;
    }

    cube_shader_->bind();
    for (std::size_t face = 0; face < light_view_projection_.size(); ++face)
    {
        cube_shader_->setMat4(
            "shadowMatrices[" + std::to_string(face) + "]", light_view_projection_[face]);
    }
    cube_shader_->setVec3("lightPos", light_position_);
    cube_shader_->setFloat("farPlane", far_plane_);
    cube_shader_->setMat4("model", geometry.model);
    cube_shader_->setBool("instanced", geometry.instanceCount > 0);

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

void PointShadow::bindDepthTexture(GLenum textureUnit)
{
    if (!isReady())
    {
        qWarning() << "PointShadow: cannot bind an uninitialized depth cubemap";
        return;
    }

    GLint previousActiveTexture = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube_texture_);
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));
}

void PointShadow::releaseGL()
{
    if (!QOpenGLContext::currentContext())
    {
        return;
    }
    if(cube_fbo_ != 0)
    {
        glDeleteFramebuffers(1, &cube_fbo_);
        cube_fbo_ = 0;
    }
    if(cube_texture_ != 0)
    {
        glDeleteTextures(1, &cube_texture_);
        cube_texture_ = 0;
    }
}

ShaderPtr PointShadow::getShader() const
{
    return cube_shader_;
}

void PointShadow::applyShadowToShader(const std::shared_ptr<Shader> &shader, GLenum textureUnit)
{
    if (!shader || !isReady())
    {
        return;
    }

    shader->setBool("shadowEnabled", false);
    shader->setBool("pointShadowEnabled", true);
    shader->SetInt("pointShadowMap", static_cast<GLint>(textureUnit - GL_TEXTURE0));
    shader->setVec3("pointLightPosition", light_position_);
    shader->setFloat("pointShadowFarPlane", far_plane_);
    bindDepthTexture(textureUnit);
}
