#include "ScreenRenderModel.h"
ScreenRenderModel::ScreenRenderModel(OperatorAction type, std::shared_ptr<Shader> shader /*= nullptr*/)
    : GraphicsEngine(type, shader)
{
    screen_shader_ = std::make_unique<Shader>("screen_vertex.vert", "screen_fragment.frag", "GeneralModel");
    color_pick_shader_ = std::make_unique<Shader>("pick_vertex.vs", "pick_fragment.fs", "GeneralModel");
}

void ScreenRenderModel::Draw()
{
#if 0
	// 保留的旧版调试渲染流程，当前由常规模型绘制路径替代。
	glDisable(GL_DEPTH_TEST);
	glViewport(0, 0, 200, 200); // 将调试画面限制在 200x200 的视口内。
	//glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

	//glClear(GL_COLOR_BUFFER_BIT);
	screen_shader_->bind();
	glBindVertexArray(quadvao_);
	glBindTexture(GL_TEXTURE_2D, m_PickTexture);	// use the color attachment texture as the texture of the quad plane
	glDrawArrays(GL_TRIANGLES, 0, 6);

	// 切换到离屏拾取帧缓冲区。
	// 设置拾取帧缓冲区对应的视口尺寸。
	glBindFramebuffer(GL_FRAMEBUFFER, m_PickFBO);
	glViewport(0, 0, m_Width, m_Height);
	// 清除离屏缓冲区前设置调试用清屏颜色。
	glClearColor(0.5f, 0.3f, 0.7f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
#endif

    default_shader_->bind();
    // 绑定用于常规绘制的顶点数组对象。
    glBindVertexArray(default_render_vao_);
    if (instance_count_ > 0)
    {
        glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(default_render_indices_.size()), GL_UNSIGNED_INT,
                                nullptr, instance_count_);
    }
    else if (default_render_indices_.empty())
    {
        glDrawArrays(GL_TRIANGLES, 0, vertex_count_);
    }
    else
    {
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(default_render_indices_.size()), GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);
    glFinish();
    // glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ScreenRenderModel::InitBufferData()
{
    screen_shader_->CreatProgram();
    screen_shader_->SetInt("screenTexture", 0);
    color_pick_shader_->CreatProgram();

    float quadVertices[] = {
        // vertex attributes for a quad that fills the entire screen in Normalized Device Coordinates.
        // positions   // texCoords
        -1.0f, 1.0f, 0.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 1.0f, 0.0f,

        -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  1.0f, 1.0f};
    glGenVertexArrays(1, &quadvao_);
    glGenBuffers(1, &quadvbo_);
    glBindVertexArray(quadvao_);
    glBindBuffer(GL_ARRAY_BUFFER, quadvbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

    // configure MSAA framebuffer
    // --------------------------

    glGenFramebuffers(1, &framebuffe_fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffe_fbo_);
    // create a multisampled color attachment texture
    unsigned int textureColorBufferMultiSampled;
    glGenTextures(1, &textureColorBufferMultiSampled);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, textureColorBufferMultiSampled);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_RGB, m_Width, m_Height, GL_TRUE);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE,
                           textureColorBufferMultiSampled, 0);
    // create a (also multisampled) renderbuffer object for depth and stencil attachments
    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, m_Width, m_Height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LogInfo("ERROR::FRAMEBUFFER:: Framebuffer is not complete!");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // glBindVertexArray(0);
    // 创建离屏帧缓冲区，用于保存对象拾取结果。
    glGenFramebuffers(1, &m_PickFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_PickFBO);

    // 创建拾取颜色纹理并分配屏幕尺寸的 RGB 存储空间。
    glGenTextures(1, &m_PickTexture);
    glBindTexture(GL_TEXTURE_2D, m_PickTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_Width, m_Height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // glBindTexture(GL_TEXTURE_2D, 0);

    // 将拾取颜色纹理绑定为帧缓冲区的颜色附件。
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_PickTexture, 0);

    // 创建深度与模板渲染缓冲区，支持遮挡判断和模板测试。
    glGenRenderbuffers(1, &m_PickRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, m_PickRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_Width, m_Height);
    // glBindRenderbuffer(GL_RENDERBUFFER, 0);
    // 将深度与模板缓冲区附加到拾取帧缓冲区。
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_PickRBO);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LogInfo("ERROR::FRAMEBUFFER:: Framebuffer is not complete!");
    }
    // 初始化结束后恢复默认帧缓冲区绑定。
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    // glBindTexture(GL_TEXTURE_2D, 0);
    // glBindRenderbuffer(GL_RENDERBUFFER, 0);

    std::cout << "FBO initialization completed" << std::endl;
}

void ScreenRenderModel::setScreenRenderVertexData(unsigned int vao, std::vector<unsigned int> indices,
                                                  std::shared_ptr<Shader> shader, int vertexCount, int instances)
{
    default_render_vao_ = vao;
    default_render_indices_ = indices;
    default_shader_ = shader;
    vertex_count_ = vertexCount;
    instance_count_ = instances;
}

std::tuple<bool, float> ScreenRenderModel::colorPick(glm::mat4 model, glm::mat4 view, glm::mat4 projection, int readX,
                                                     int readY, int objetc_id)
{
    LogInfo("========================== START PICKING =======================");
#if 1
    // 暂存当前 OpenGL 状态，拾取完成后恢复调用方的渲染环境。
    GLint currentFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &currentFBO);
    GLint currentReadBuffer;
    glGetIntegerv(GL_READ_BUFFER, &currentReadBuffer);
    GLfloat clearColor[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
    const GLboolean stencilEnabled = glIsEnabled(GL_STENCIL_TEST);
    glDisable(GL_STENCIL_TEST);
    glClearColor(0, 0, 0, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, m_PickFBO);
    glViewport(0, 0, m_Width, m_Height);

    LogInfo("PickModel: width: {} height: {}", m_Width, m_Height);

    // 清除拾取缓冲区，为本次离屏绘制准备干净的颜色和深度数据。
    // glClearColor(0.5f, 0.3f, 0.7f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // 将当前模型的变换和实例化状态传入颜色拾取着色器。
    color_pick_shader_->bind();
    color_pick_shader_->setMat4("projection", projection);
    color_pick_shader_->setMat4("view", view);
    color_pick_shader_->setMat4("model", model);
    color_pick_shader_->setBool("instanced", instance_count_ > 0);

    // 将对象编号编码成颜色写入拾取着色器。
    glm::vec3 pickColor = idToColor(objetc_id);
    LogInfo("Object ID {} \t Pick RGB:{},{},{}", objetc_id, (float)pickColor.r, (float)pickColor.g, (float)pickColor.b);
    color_pick_shader_->setVec3("pickColor", pickColor);

    glBindVertexArray(default_render_vao_);
    if (instance_count_ > 0)
    {
        glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(default_render_indices_.size()), GL_UNSIGNED_INT,
                                nullptr, instance_count_);
    }
    else if (default_render_indices_.empty())
    {
        glDrawArrays(GL_TRIANGLES, 0, vertex_count_);
    }
    else
    {
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(default_render_indices_.size()), GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);

    glFinish();

    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_PickFBO);
    // glReadBuffer(GL_COLOR_ATTACHMENT0);
    // 读取鼠标位置对应的拾取颜色像素。
    unsigned char pixel[4] = {0, 0, 0, 0};
    glReadPixels(readX, readY, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, pixel);
    // 将颜色像素解码为对象编号。
    int pickedID = colorToId(glm::vec3(pixel[0], pixel[1], pixel[2]));

    // glReadBuffer(GL_COLOR_ATTACHMENT1);
    float depth;
    glReadPixels(readX, readY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
    /*GLint srgb;
    glGetIntegerv(GL_FRAMEBUFFER_SRGB, &srgb);*/
    LogInfo("Picked ID {} \t Pixel RGB:{},{},{}  Depth:{}", pickedID, (int)pixel[0], (int)pixel[1], (int)pixel[2],
            depth);
    // 恢复拾取前的帧缓冲区、读缓冲区、清屏颜色和模板测试状态。
    glBindFramebuffer(GL_FRAMEBUFFER, currentFBO);
    glReadBuffer(currentReadBuffer);
    glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
    if (stencilEnabled)
    {
        glEnable(GL_STENCIL_TEST);
    }
    glViewport(0, 0, m_Width, m_Height);
    return std::make_tuple(pickedID == objetc_id, depth);
#endif
}

void ScreenRenderModel::drawTexture()
{
    // 绘制屏幕四边形前关闭深度测试，避免覆盖关系影响后处理显示。
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, m_Width, m_Height);
    // glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    // glClear(GL_COLOR_BUFFER_BIT);
    screen_shader_->bind();
    screen_shader_->SetInt("rendertype", render_type_);

    glBindVertexArray(quadvao_);
    glBindTexture(GL_TEXTURE_2D, m_PickTexture); // use the color attachment texture as the texture of the quad plane
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // glBindFramebuffer(GL_FRAMEBUFFER, m_PickFBO);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffe_fbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_PickFBO);
    glBlitFramebuffer(0, 0, m_Width, m_Height, 0, 0, m_Width, m_Height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    glViewport(0, 0, m_Width, m_Height);
    // 屏幕纹理合成后清理颜色和深度缓冲区。
    glClearColor(0.5f, 0.3f, 0.7f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
}

void ScreenRenderModel::setRenderType(int type)
{
    render_type_ = type;
}

int ScreenRenderModel::getRenderType()
{
    return render_type_;
}

glm::vec3 ScreenRenderModel::idToColor(int id)
{
    float r = ((id >> 0) & 0xFF) / 255.0f;
    float g = ((id >> 8) & 0xFF) / 255.0f;
    float b = ((id >> 16) & 0xFF) / 255.0f;
    return glm::vec3(r, g, b);
}

int ScreenRenderModel::colorToId(const glm::vec3 &color)
{
    int r = int(color.r * 255.0f + 0.5f);
    int g = int(color.g * 255.0f + 0.5f);
    int b = int(color.b * 255.0f + 0.5f);
    return (r / 255 | (g << 8) / 255 | (b << 16) / 255);
}
