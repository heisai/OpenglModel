#pragma once
#include "../../Common/OpengHearder.h"
#include <qdebug.h>
#include <QUuid>
#include "../Render/LightConfig.h"
// 命名规范说明：
// - 类型名使用 PascalCase（首字母大写）。
// - 成员函数使用 camelCase（首字母小写）。
// - 成员变量使用下划线后缀，例如 width_。
// - 常量建议使用前缀 K，例如 KExampleValue。
// 注释统一使用简洁中文，避免歧义并便于长期维护。

class ManageEngine : public QObject
{
    Q_OBJECT
  public:
    // 初始化管理器并注册模型工厂与渲染操作。
    ManageEngine();

    // 视图与窗口尺寸
    // 更新投影参数，并同步所有渲染对象的尺寸。
    void setViewSize(int width, int height);
    // 创建模型
    // 根据类型创建模型并返回唯一名称。
    QString createModel(OperatorAction type);
    // 删除指定类型或当前选中模型，并处理相关状态。
    QString removeModel(OperatorAction type);
    // 渲染 / 拾取 / 初始化
    // 执行每帧渲染流程并同步光照参数。
    void paintGl();
    // 执行颜色拾取，返回选中模型的变换数据。
    MvpDataPtr pickModel(int xpos, int ypos);
    // 按名称选择可编辑模型；空名称清除选择。
    void selectModel(const QString& model_name);
    MvpDataPtr selectedTransform() const;
    // 在当前 OpenGL 上下文中初始化渲染资源。
    void initializeGl();
    // 更新当前选中模型的材质参数。
    void setPropertyData(const Utils::Material &material_);
    // Validate and atomically apply the full panel; reject invalid input without changing state.
    bool applyLightPanelData(const Lighting::LightPanelData &data);
    // Update the selected object's independent transform, axes and light state.
    void updateSelectedTransform(const glm::vec3 &position, const glm::mat4 &rotation, const glm::vec3 &scale);
    // Return the primary light's complete editing snapshot for UI feedback.
    Lighting::LightPanelData currentLightPanelData() const
    {
        return light_state_.panel;
    }
    // Read the synchronized world-space configuration used by all renderables.
    const Lighting::LightConfig &lightConfig() const
    {
        return light_state_.config;
    }

  private:
    Lighting::LightState light_state_;
    // 同步灯光面板与渲染态（灯光模型、轴、UI通知）。
    void syncLight();

    // 注册模型与渲染操作的工厂映射。
    void registerEngineModel();
    // 创建坐标轴模型（XYZ参考轴）。
    GraphicsEnginePtr createAxisEngine();
    // 创建地面网格模型。
    GraphicsEnginePtr createGridEngine();
    // 创建立方体模型。
    GraphicsEnginePtr createCubeEngine();
    // 创建光源可视化模型。
    GraphicsEnginePtr createLightEngine();
    // 创建圆环模型。
    GraphicsEnginePtr createToursEngine();
    // 创建圆柱模型。
    GraphicsEnginePtr createCylinderEngine();
    // 创建天空盒模型。
    GraphicsEnginePtr createSkyBoxEngine();
    // 创建行星模型。
    GraphicsEnginePtr createPlanteEngine();

    // 后处理：反色。
    GraphicsEnginePtr createInversionRender();
    // 后处理：灰度。
    GraphicsEnginePtr createGrayscaleRender();
    // 后处理：锐化。
    GraphicsEnginePtr createSharpenRender();
    // 后处理：模糊。
    GraphicsEnginePtr createBlurRender();
    // 后处理：边缘检测。
    GraphicsEnginePtr createDetectionRender();
    // 后处理：爆炸效果。
    GraphicsEnginePtr createBlastingRender();
    // 清除后处理效果。
    GraphicsEnginePtr clearRender();
	// 创建阴影映射通道。
    GraphicsEnginePtr createShadowMapPass();
    // GraphicsEnginePtr createInversionRender();

    // 预留：外部模型加载（当前未实现）。
    void createLoadModelEngine();
    // 预留：混合模型创建（当前未实现）。
    void createMixEngine();
    // 控制坐标轴模型显示状态。
    void showAxisModel(bool flag);

  protected:
    // 将模型加入场景并完成初始变换设置。
    void addEngine(const GraphicsEnginePtr &graphics);
    // 为模型名追加序号，保证同类型名称唯一。
    void generateUuid(QString &model_name);
  signals:
    // 选中模型信号：通知界面当前选中模型名。
    void selectModelSignals(const QString model_uuid);
    void selectedTransformChanged();
    // 光照变更信号：通知界面刷新灯光状态。
    void lightChanged();
    // 光照编辑被拒绝信号：携带失败原因。
    void lightEditRejected(const QString &message);

  public:
    std::list<GraphicsEnginePtr> list_graphic_;
    std::map<OperatorAction, std::function<GraphicsEnginePtr(void)>> map_graphicengine_createfunc_;
    int width_ = 0;
    int height_ = 0;
    std::unique_ptr<ScreenRenderModel> screen_render_model_;
    std::unique_ptr<ShadowMapPass> shadow_map_pass_; 
    // 模型名到序号的映射，用于生成唯一名称。
    std::map<QString, unsigned int> map_model_id_;
};
