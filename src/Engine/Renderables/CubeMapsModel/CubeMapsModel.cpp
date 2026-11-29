#include "CubeMapsModel.h"
#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"
CubeMapsModel::CubeMapsModel(OperatorAction type, std::shared_ptr<Shader> shader /*= nullptr*/)
    : GraphicsEngine(type, shader)
{
    // 天空盒的 OpenGL 缓冲区在上下文就绪后由 InitBufferData 创建。
}

void CubeMapsModel::Draw()
{
    glDepthFunc(GL_LEQUAL);

    default_shader_->bind();
    glm::mat4 view_ = glm::mat4(glm::mat3(mvp_data_->view_));
    default_shader_->setMat4("view", view_);
    default_shader_->setMat4("projection", mvp_data_->projection_);
    // cubes
    glBindVertexArray(m_VAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureid_);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthFunc(GL_LESS);
}

void CubeMapsModel::InitBufferData()
{

    default_shader_->CreatProgram();

    // glEnable(GL_DEPTH_TEST);
    // glDepthFunc(GL_LESS);
    // 创建天空盒顶点数组对象。
    glGenVertexArrays(1, &m_VAO);
    // 将后续顶点缓冲区配置记录到该顶点数组对象。
    glBindVertexArray(m_VAO);

    // 上传立方体位置数据，供天空盒绘制使用。
    glGenBuffers(1, &m_VBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, cubeVertices.size() * sizeof(float), cubeVertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    textureid_ = loadCubemap(faces);

    default_shader_->SetInt("skybox", 0);
}

unsigned int CubeMapsModel::loadCubemap(std::vector<std::string> faces)
{
    unsigned int textureID;
#if 1
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
    int width, height, nrChannels;
    for (int i = 0; i < faces.size(); i++)
    {
        LogInfo("jpd:{}", faces[i].c_str());
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE,
                         data);
            stbi_image_free(data);
        }
        else
        {
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
#endif
    return textureID;
}
