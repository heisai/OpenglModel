#include "ManageEngine.h"
#include "../../Common/Translator.h"
#include <cmath>

namespace
{
// 校验三维向量是否有限，防止 NaN/Inf 进入场景状态。
bool finiteVector(const glm::vec3 &value)
{
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

// 仿 Blender 默认“用户透视”：相机位于场景右前上方，斜向俯视原点，地平线落在画面上部。
glm::mat4 defaultViewMatrix()
{
    constexpr float distance = 10.0f;
    const float yaw = glm::radians(40.0f);
    const float pitch = glm::radians(18.0f);
    const glm::vec3 target(0.0f);
    const glm::vec3 eye = target + distance * glm::vec3(std::cos(pitch) * std::sin(yaw), std::sin(pitch),
                                                        std::cos(pitch) * std::cos(yaw));
    return glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 defaultProjectionMatrix(int width, int height)
{
    const float aspect = width > 0 && height > 0 ? float(width) / float(height) : 4.0f / 3.0f;
    return glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
}

// Validate the full draft before committing any field; UI and gizmo edits share these rules.
QString validateLightPanelData(const Lighting::LightPanelData &data)
{
    const bool validType = data.type == Lighting::LightType::Directional || data.type == Lighting::LightType::Point ||
                           data.type == Lighting::LightType::Spot;
    const bool validMode = data.mode == Lighting::LightMode::Single || data.mode == Lighting::LightMode::Multiple;
    if (!validType || !validMode)
    {
        return TR("Invalid light type or mode");
    }
    const float directionLengthSquared = glm::dot(data.direction, data.direction);
    if (!finiteVector(data.position) || !finiteVector(data.direction) || !std::isfinite(directionLengthSquared) ||
        !std::isfinite(data.innerAngleDegrees) || !std::isfinite(data.outerAngleDegrees))
    {
        return TR("Light values must be finite");
    }
    if (directionLengthSquared < 1e-8f || data.innerAngleDegrees < 0.0f ||
        data.innerAngleDegrees >= data.outerAngleDegrees || data.outerAngleDegrees >= 90.0f)
    {
        return TR("Direction must be nonzero and 0 <= inner < outer < 90 degrees");
    }
    return {};
}

bool buildPrimaryLightSpaceMatrix(const Lighting::LightConfig &config, glm::mat4 &matrix)
{
    if (config.lights.empty() || !config.lights.front().enabled)
    {
        return false;
    }

    const auto &parameters = config.lights.front().parameters;
    glm::vec3 direction(0.0f);
    glm::vec3 eye(0.0f);
    glm::mat4 projection(1.0f);
    constexpr float extent = 10.0f;
    constexpr float nearPlane = 0.1f;
    constexpr float farPlane = 40.0f;

    if (const auto *directional = std::get_if<Lighting::DirectionalLight>(&parameters))
    {
        direction = directional->direction;
        projection = glm::ortho(-extent, extent, -extent, extent, nearPlane, farPlane);
    }
    else if (const auto *spot = std::get_if<Lighting::SpotLight>(&parameters))
    {
        direction = spot->direction;
        eye = spot->position;
        if (!finiteVector(eye) || !std::isfinite(spot->outerAngleDegrees) ||
            spot->outerAngleDegrees <= 0.0f || spot->outerAngleDegrees >= 90.0f)
        {
            qWarning() << "Invalid spot light shadow parameters";
            return false;
        }
        projection = glm::perspective(glm::radians(2.0f * spot->outerAngleDegrees), 1.0f,
                                      nearPlane, farPlane);
    }
    else
    {
        static bool warnedPointLight = false;
        if (!warnedPointLight)
        {
            qWarning() << "Point-light shadows require a depth cubemap and are not supported";
            warnedPointLight = true;
        }
        return false;
    }

    const float directionLengthSquared = glm::dot(direction, direction);
    if (!finiteVector(direction) || !std::isfinite(directionLengthSquared) || directionLengthSquared < 1e-8f)
    {
        qWarning() << "Invalid shadow light direction";
        return false;
    }

    direction = glm::normalize(direction);
    if (std::holds_alternative<Lighting::DirectionalLight>(parameters))
    {
        eye = -direction * 20.0f;
    }

    const glm::vec3 up = std::abs(direction.y) > 0.99f
        ? glm::vec3(0.0f, 0.0f, 1.0f)
        : glm::vec3(0.0f, 1.0f, 0.0f);
    matrix = projection * glm::lookAt(eye, eye + direction, up);
    return true;
}
} // namespace

ManageEngine::ManageEngine() : screen_render_model_(nullptr)
{
    registerEngineModel();
    syncLight();
}

void ManageEngine::setViewSize(int width, int height)
{
    width_ = width;
    height_ = height;
    if (width > 0 && height > 0)
    {
        const auto projection = defaultProjectionMatrix(width, height);
        for (const auto &graphic : list_graphic_)
        {
            graphic->SetViewSize(width, height);
            graphic->setProjectionData(projection);
        }
    }

    if (screen_render_model_)
    {
        screen_render_model_->SetViewSize(width, height);
    }
}

QString ManageEngine::createModel(OperatorAction type)
{
    QString model_uuid = "";
    // 根据操作类型查找并创建对应引擎实例。
    auto iter = map_graphicengine_createfunc_.find(type);
    if (iter != map_graphicengine_createfunc_.end())
    {
        GraphicsEnginePtr ptr = iter->second();
        if (!ptr)
        {
            return model_uuid; // 渲染开关类操作可能不返回具体模型。
        }
        addEngine(ptr);
        model_uuid = ptr->getModelName();
    }
    if (screen_render_model_ == nullptr)
    {
        screen_render_model_ = std::make_unique<ScreenRenderModel>(OperatorAction::CreatTourse);
        screen_render_model_->SetViewSize(width_, height_);
    }
	if (shadow_map_pass_ == nullptr)
	{
		shadow_map_pass_ = std::make_unique<ShadowMapPass>(OperatorAction::RenderShadow);
		shadow_map_pass_->SetViewSize(2048, 2048);
	}
    return model_uuid;
}

QString ManageEngine::removeModel(OperatorAction type)
{

    QString model_uuid = "";
    if (type == OperatorAction::ClearBlasting) // 清除当前选中模型的爆炸效果。
    {
        auto iter = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                                 [](GraphicsEnginePtr graphic_) { return (graphic_->getCheck() == true); });

        if (iter != list_graphic_.end())
        {
            (*iter)->getMvpData()->blasting_flag_ = false;
        }
        return "";
    }
    auto iter = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                             [type](const GraphicsEnginePtr &graphic)
                             {
                                 if (type == OperatorAction::ClearSkyBox)
                                 {
                                     return graphic->getModeltype() == OperatorAction::ClearSkyBox;
                                 }
                                 return graphic->getCheck();
                             });

    if (iter == list_graphic_.end())
    {
        return {};
    }
    const QString removedName = (*iter)->getModelName();
    const bool wasSelected = (*iter)->getCheck();
    list_graphic_.erase(iter);
    if (wasSelected)
    {
        selectModel(QString());
    }
    return removedName;
}

void ManageEngine::registerEngineModel()
{

    // 注册图元创建与后处理渲染操作。
    // 立方体
    map_graphicengine_createfunc_.insert({OperatorAction::CreatCube, std::bind(&ManageEngine::createCubeEngine, this)});
    // 圆环
    map_graphicengine_createfunc_.insert(
        {OperatorAction::CreatTourse, std::bind(&ManageEngine::createToursEngine, this)});
    // 圆柱
    map_graphicengine_createfunc_.insert(
        {OperatorAction::CreatCyliner, std::bind(&ManageEngine::createCylinderEngine, this)});
    // 天空盒
    map_graphicengine_createfunc_.insert(
        {OperatorAction::ClearSkyBox, std::bind(&ManageEngine::createSkyBoxEngine, this)});
    // 网格地面
    map_graphicengine_createfunc_.insert({OperatorAction::CreatGrid, std::bind(&ManageEngine::createGridEngine, this)});
    // 行星
    map_graphicengine_createfunc_.insert(
        {OperatorAction::CreatPlanet, std::bind(&ManageEngine::createPlanteEngine, this)});
    // 反色后处理
    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderInversion, std::bind(&ManageEngine::createInversionRender, this)});
    // 灰度后处理
    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderGrayscale, std::bind(&ManageEngine::createGrayscaleRender, this)});

    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderSharpen, std::bind(&ManageEngine::createSharpenRender, this)}); // 锐化

    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderBlur, std::bind(&ManageEngine::createBlurRender, this)}); // 模糊

    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderDetection, std::bind(&ManageEngine::createDetectionRender, this)}); // 边缘检测

    map_graphicengine_createfunc_.insert(
        {OperatorAction::RenderBlasting, std::bind(&ManageEngine::createBlastingRender, this)}); // 爆炸效果

    map_graphicengine_createfunc_.insert(
        {OperatorAction::ClearRender, std::bind(&ManageEngine::clearRender, this)}); // 关闭后处理

    // 坐标轴
    map_graphicengine_createfunc_.insert({OperatorAction::CreatAxis, std::bind(&ManageEngine::createAxisEngine, this)});
    // 光源
    map_graphicengine_createfunc_.insert(
        {OperatorAction::CreatLight, std::bind(&ManageEngine::createLightEngine, this)});
    // 阴影通道
	map_graphicengine_createfunc_.insert(
		{ OperatorAction::RenderShadow, std::bind(&ManageEngine::createShadowMapPass, this) });
}

GraphicsEnginePtr ManageEngine::createAxisEngine()
{
    ShaderPtr light_shader =
        std::make_shared<Shader>("axis_vertex.vert", "axis_fragment.frag", "axis_geometry.geom", "GeneralModel");
    GraphicsEnginePtr basic_light_engine = std::make_shared<AxisModel>(OperatorAction::CreatAxis, light_shader);
    basic_light_engine->SetViewSize(width_, height_);
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createGridEngine()
{
    ShaderPtr light_shader = std::make_shared<Shader>("grid_vertex.vert", "scene_fragment.frag", "GridModel");
    GraphicsEnginePtr engine = std::make_shared<GridModel>(OperatorAction::CreatGrid, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createCubeEngine()
{
    ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vert", "scene_fragment.frag", "ShaderModel");
    GraphicsEnginePtr engine = std::make_shared<ShaderModel>(OperatorAction::CreatCube, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createLightEngine()
{
    ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vert", "fragment_shader.frag", "LightModel");
    GraphicsEnginePtr light_engine = std::make_shared<LightModel>(OperatorAction::CreatLight, light_shader);
    light_engine->SetViewSize(width_, height_);
    return light_engine;
}

GraphicsEnginePtr ManageEngine::createToursEngine()
{
    ////"geometry_shader.geom"
    // ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vert", "fragment_shader.frag",
    // "geometry_shader.geom", "GeneralModel");
    //   GraphicsEnginePtr basic_light_engine =
    //   std::make_shared<GeneralModel>(OperatorAction::CreatTourse,light_shader);
    //   basic_light_engine->SetViewSize(width_, height_);
    //   return basic_light_engine;

    ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vert", "scene_fragment.frag", "ShaderModel");
    GraphicsEnginePtr engine = std::make_shared<ShaderModel>(OperatorAction::CreatTourse, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createCylinderEngine()
{
 ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vert", "scene_fragment.frag", "ShaderModel");
    GraphicsEnginePtr engine = std::make_shared<ShaderModel>(OperatorAction::CreatCyliner, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createSkyBoxEngine()
{
    ShaderPtr light_shader = std::make_shared<Shader>("vertex_shader.vs", "fragment_shader.fs", "CubeMapsModel");
    GraphicsEnginePtr engine = std::make_shared<CubeMapsModel>(OperatorAction::ClearSkyBox, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createPlanteEngine()
{
    ShaderPtr light_shader =
        std::make_shared<Shader>("vertex_shader.vert", "..\\common\\scene_fragment.frag", "PlanteModel");
    GraphicsEnginePtr engine = std::make_shared<PlanetModel>(OperatorAction::CreatTourse, light_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

GraphicsEnginePtr ManageEngine::createInversionRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(1);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createGrayscaleRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(2);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createSharpenRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(3);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createBlurRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(4);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createDetectionRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(5);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createBlastingRender()
{
    auto iter = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                             [](GraphicsEnginePtr graphic_) { return (graphic_->getCheck() == true); });

    if (iter != list_graphic_.end())
    {
        (*iter)->getMvpData()->blasting_flag_ = true;
    }

    return nullptr;
}

GraphicsEnginePtr ManageEngine::clearRender()
{
    GraphicsEnginePtr basic_light_engine = nullptr;
    if (screen_render_model_)
    {
        screen_render_model_->setRenderType(0);
    }
    return basic_light_engine;
}

GraphicsEnginePtr ManageEngine::createShadowMapPass()
{
    ShaderPtr depth_shader =
        std::make_shared<Shader>("shadow_depth.vert", "shadow_depth.frag", "ShadowMapPass");
    GraphicsEnginePtr engine = std::make_shared<ShadowMapPass>(OperatorAction::RenderShadow, depth_shader);
    engine->SetViewSize(width_, height_);
    return engine;
}

void ManageEngine::createLoadModelEngine()
{
    // ShaderPtr model_shader = std::make_shared<Shader>("123.vert", "456.frag", "LoadModel");
    // GraphicsEnginePtr load_model_engine = std::make_shared<LoadModelEngine>(model_shader);
    // addEngine(generateUuid(), load_model_engine, model_shader);
}

void ManageEngine::createMixEngine()
{
    // ShaderPtr model_shader = std::make_shared<Shader>("123.vert", "456.frag", "MixEngine");
    // GraphicsEnginePtr mix_engine = std::make_shared<MixEngine>(model_shader);
    // addEngine(generateUuid(), mix_engine, model_shader);
}
void ManageEngine::showAxisModel(bool flag)
{
    auto iter = std::find_if(list_graphic_.begin(), list_graphic_.end(), [flag](GraphicsEnginePtr graphic_)
                             { return graphic_->getModeltype() == OperatorAction::CreatAxis; });
    if (iter != list_graphic_.end())
    {
        (*iter)->setShown(flag);
    }
}
void ManageEngine::addEngine(const GraphicsEnginePtr &graphics)
{
    if (graphics == nullptr)
    {
        return;
    }
    auto data = graphics->getMvpData();
    graphics->setViewData(defaultViewMatrix());
    if (graphics->getModeltype() == OperatorAction::CreatLight)
    {
        data->position_ = light_state_.panel.position;
        // 灯光只是位置标记，缩小显示以免遮挡场景中的模型（类似 Blender 的灯光图标）。
        data->scale_ = glm::vec3(0.25f);
    }
    data->rebuildModel();
    graphics->setProjectionData(defaultProjectionMatrix(width_, height_));
    if (graphics->getModeltype() == OperatorAction::ClearSkyBox)
    {
        list_graphic_.push_front(graphics);
    }
    else
    {
        list_graphic_.push_back(graphics);
    }

    for (const auto &graphic : list_graphic_)
    {
        LogInfo("OperatorAction:{} ", int(graphic->getModeltype()));
    }

    QString model_name = graphics->getModelName();
    generateUuid(model_name);
    graphics->setModelName(model_name);
}

void ManageEngine::generateUuid(QString &model_name)
{
    auto iter = map_model_id_.find(model_name);
    if (iter != map_model_id_.end())
    {
        map_model_id_[model_name]++;
        model_name = model_name + "." + QString("%1").arg(map_model_id_[model_name], 3, 10, '0');
    }
    else
    {
        map_model_id_[model_name] = 0;
    }
}
void ManageEngine::initializeGl()
{

    for (const auto &graphic_ : list_graphic_)
    {
        graphic_->InitBufferData();
    }
    if (screen_render_model_)
    {
        screen_render_model_->InitBufferData();
    }
    if (shadow_map_pass_)
    {
        shadow_map_pass_->InitBufferData();
    }
}

// Derive the render configuration and lamp transform from the accepted panel state, then notify the UI.
void ManageEngine::syncLight()
{
    auto &config = light_state_.config;
    if (config.lights.empty())
    {
        qWarning() << "Cannot synchronize an empty light configuration";
        return;
    }
    const auto &panel = light_state_.panel;
    config.mode = panel.mode;
    auto &parameters = config.lights.front().parameters;
    // Only the primary light's parameters are derived; colors, enabled state and other presets stay intact.
    switch (panel.type)
    {
    case Lighting::LightType::Directional:
        parameters = Lighting::DirectionalLight{panel.direction};
        break;
    case Lighting::LightType::Point:
        parameters = Lighting::PointLight{panel.position, light_state_.attenuation};
        break;
    case Lighting::LightType::Spot:
        parameters = Lighting::SpotLight{panel.position, panel.direction, light_state_.attenuation,
                                         panel.innerAngleDegrees, panel.outerAngleDegrees};
        break;
    }
    for (const auto &graphic : list_graphic_)
    {
        if (graphic->getModeltype() == OperatorAction::CreatLight)
        {
            auto data = graphic->getMvpData();
            data->position_ = panel.position;
            data->rebuildModel();
            if (graphic->getCheck())
            {
                for (const auto &axis : list_graphic_)
                {
                    if (axis->getModeltype() == OperatorAction::CreatAxis)
                    {
                        axis->setModelData(data->model_);
                    }
                }
            }
        }
    }
    emit lightChanged();
    emit selectedTransformChanged();
}

// Commit all panel fields together only after validation; rejected drafts leave the scene unchanged.
bool ManageEngine::applyLightPanelData(const Lighting::LightPanelData &data)
{
    const QString error = validateLightPanelData(data);
    if (!error.isEmpty())
    {
        qWarning() << "Light panel update rejected:" << error;
        emit lightEditRejected(error);
        return false;
    }
    light_state_.panel = data;
    syncLight();
    return true;
}

void ManageEngine::updateSelectedTransform(const glm::vec3 &position, const glm::mat4 &rotation, const glm::vec3 &scale)
{
    bool finiteRotation = true;
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            finiteRotation = finiteRotation && std::isfinite(rotation[column][row]);
        }
    }
    if (!finiteVector(position) || !finiteVector(scale) || !finiteRotation || scale.x <= 0.0f || scale.y <= 0.0f ||
        scale.z <= 0.0f)
    {
        qWarning() << "Invalid object transform";
        return;
    }
    auto it = std::find_if(list_graphic_.begin(), list_graphic_.end(), [](const auto &g) { return g->getCheck(); });
    if (it == list_graphic_.end())
    {
        return;
    }
    auto data = (*it)->getMvpData();
    if ((*it)->getModeltype() == OperatorAction::CreatLight)
    {
        auto panel = light_state_.panel;
        // Translation does not steer the light; only the rotation delta changes direction.
        panel.direction = glm::vec3(rotation * glm::inverse(data->rotation_) * glm::vec4(panel.direction, 0.0f));
        panel.position = position;
        const QString error = validateLightPanelData(panel);
        if (!error.isEmpty())
        {
            qWarning() << "Light transform rejected:" << error;
            emit lightEditRejected(error);
            return;
        }
        light_state_.panel = panel;
    }
    data->position_ = position;
    data->rotation_ = rotation;
    data->scale_ = scale;
    data->rebuildModel();
    for (const auto &graphic : list_graphic_)
    {
        if (graphic->getModeltype() == OperatorAction::CreatAxis)
        {
            graphic->setModelData(data->model_);
        }
    }
    if ((*it)->getModeltype() == OperatorAction::CreatLight)
    {
        syncLight();
    }
    else
    {
        emit selectedTransformChanged();
    }
}

MvpDataPtr ManageEngine::selectedTransform() const
{
    auto it = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                          [](const auto& graphic) { return graphic->getCheck(); });
    return it != list_graphic_.end() ? (*it)->getMvpData() : nullptr;
}

void ManageEngine::selectModel(const QString& model_name)
{
    GraphicsEnginePtr selected;
    if (!model_name.isEmpty())
    {
        auto it = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                              [&model_name](const auto& graphic) { return graphic->getModelName() == model_name; });
        if (it == list_graphic_.end())
        {
            qWarning() << "Cannot select a missing model:" << model_name;
        }
        else if ((*it)->getModeltype() != OperatorAction::CreatAxis &&
                 (*it)->getModeltype() != OperatorAction::ClearSkyBox)
        {
            selected = *it;
        }
    }
    for (const auto& graphic : list_graphic_)
    {
        graphic->setChecked(graphic == selected);
        if (selected && graphic->getModeltype() == OperatorAction::CreatAxis)
        {
            graphic->setModelData(selected->getMvpData()->model_);
        }
    }
    showAxisModel(selected != nullptr);
    emit selectModelSignals(selected ? selected->getModelName() : QString());
    emit selectedTransformChanged();
}

void ManageEngine::setPropertyData(const Utils::Material &material_)
{

    auto iter = std::find_if(list_graphic_.begin(), list_graphic_.end(),
                             [](GraphicsEnginePtr graphic_) { return (graphic_->getCheck() == true); });
    if (iter != list_graphic_.end())
    {
        (*iter)->setMaterialData(material_);
    }
}

void ManageEngine::paintGl()
{
    if (list_graphic_.empty())
    {
        return;
    }

    bool shadowReady = false;
    glm::mat4 lightSpaceMatrix(1.0f);
    if (shadow_map_pass_ && shadow_map_pass_->isReady() &&
        buildPrimaryLightSpaceMatrix(light_state_.config, lightSpaceMatrix))
    {
        shadow_map_pass_->setLightSpaceMatrix(lightSpaceMatrix);
        shadow_map_pass_->beginRenderPass();
        for (const auto &graphic : list_graphic_)
        {
            const auto type = graphic->getModeltype();
            const bool cubeOrRing = type == OperatorAction::CreatCube || type == OperatorAction::CreatTourse;
            if (!cubeOrRing || dynamic_cast<PlanetModel *>(graphic.get()))
            {
                continue;
            }
            shadow_map_pass_->setRenderData(graphic->getMesh(), graphic->getMvpData(), 0);
            shadow_map_pass_->Draw();
        }
        shadow_map_pass_->endRenderPass();
        shadowReady = true;
    }

    // Render the scene from the camera after the light-space depth pass.
    for (const auto &graphic_ : list_graphic_)
    {
        if (graphic_->getDefaultShader())
        {
            graphic_->getDefaultShader()->bind();
            // 每个对象各自维护变换矩阵，这里统一同步灯光参数。
            graphic_->getDefaultShader()->setLights(light_state_.config);
            if (graphic_->getModeltype() == OperatorAction::CreatGrid)
            {
                const auto shader = graphic_->getDefaultShader();
                shader->setBool("shadowEnabled", shadowReady);
                shader->SetInt("shadowMap", 2);
                if (shadowReady)
                {
                    shader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
                    shadow_map_pass_->bindDepthTexture(GL_TEXTURE2);
                }
            }
            graphic_->Draw();
        }
    }
    // 模型列表为空时无需继续后处理。
    if (list_graphic_.empty())
    {
        return;
    }

    if (screen_render_model_ && screen_render_model_->getRenderType() != 0)
    {
        screen_render_model_->drawTexture();
        for (const auto &graphic_ : list_graphic_)
        {
            MeshPtr mesh = graphic_->getMesh();
            auto *planet = dynamic_cast<PlanetModel *>(graphic_.get());
            screen_render_model_->setScreenRenderVertexData(
                mesh->vao_, mesh->data_.indices, graphic_->getDefaultShader(),
                static_cast<int>(mesh->data_.vertices.size()), planet ? planet->instanceCount() : 0);
            screen_render_model_->Draw();
        }
    }
}

MvpDataPtr ManageEngine::pickModel(int xpos, int ypos)
{
    MvpDataPtr mvp_data = nullptr;
    if (list_graphic_.empty())
    {
        selectModel(QString());
        return mvp_data;
    }
    // 进入拾取前先清空上一帧的选中状态。
    std::for_each(list_graphic_.begin(), list_graphic_.end(), [](auto graphic_) { graphic_->setChecked(false); });

    int object_id = 1;
    std::map<float, GraphicsEnginePtr> map_engineptr;
    for (auto &graphic_ : list_graphic_)
    {
        if (graphic_->getModeltype() == OperatorAction::CreatAxis ||
            graphic_->getModeltype() == OperatorAction::ClearSkyBox)
        {
            continue;
        }
        MvpDataPtr mvp = graphic_->getMvpData();
        MeshPtr mesh = graphic_->getMesh();
        auto *planet = dynamic_cast<PlanetModel *>(graphic_.get());
        screen_render_model_->setScreenRenderVertexData(mesh->vao_, mesh->data_.indices, nullptr,
                                                        static_cast<int>(mesh->data_.vertices.size()),
                                                        planet ? planet->instanceCount() : 0);
        auto [selected, depth] =
            screen_render_model_->colorPick(mvp->model_, mvp->view_, mvp->projection_, xpos, ypos, object_id);
        if (selected)
        {
            LogInfo("��Selected �� ColorID: {} \n Depth: {}", object_id, depth);
            map_engineptr[depth] = graphic_;
        }
        ++object_id;
    }
    if (!map_engineptr.empty())
    {
        selectModel(map_engineptr.begin()->second->getModelName());
        return selectedTransform();
    }
    else
    {
        selectModel(QString());
        return mvp_data;
    }
}


