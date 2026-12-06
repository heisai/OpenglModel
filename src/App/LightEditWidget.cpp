#include "LightEditWidget.h"
#include "ui_LightEditWidget.h"
#include "../Common/Translator.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QSignalBlocker>
#include <QGridLayout>
#include <type_traits>

namespace
{
void changeLightType(Lighting::Light &light, Lighting::LightType type)
{
    const auto currentType = std::holds_alternative<Lighting::DirectionalLight>(light.parameters)
                                 ? Lighting::LightType::Directional
                             : std::holds_alternative<Lighting::PointLight>(light.parameters)
                                 ? Lighting::LightType::Point
                                 : Lighting::LightType::Spot;
    if (currentType == type)
    {
        return;
    }

    glm::vec3 position = Lighting::Defaults::kPrimaryPosition;
    glm::vec3 direction = Lighting::Defaults::kPrimaryDirection;
    float innerAngleDegrees = Lighting::Defaults::kInnerAngleDegrees;
    float outerAngleDegrees = Lighting::Defaults::kOuterAngleDegrees;
    Lighting::Attenuation attenuation;

    std::visit(
        [&](const auto &parameters)
        {
            using T = std::decay_t<decltype(parameters)>;
            if constexpr (std::is_same_v<T, Lighting::PointLight>)
            {
                position = parameters.position;
                attenuation = parameters.attenuation;
            }
            else if constexpr (std::is_same_v<T, Lighting::SpotLight>)
            {
                position = parameters.position;
                direction = parameters.direction;
                attenuation = parameters.attenuation;
                innerAngleDegrees = parameters.innerAngleDegrees;
                outerAngleDegrees = parameters.outerAngleDegrees;
            }
            else
            {
                direction = parameters.direction;
            }
        },
        light.parameters);

    switch (type)
    {
    case Lighting::LightType::Directional:
        light.parameters = Lighting::DirectionalLight{direction};
        break;
    case Lighting::LightType::Point:
        light.parameters = Lighting::PointLight{position, attenuation};
        break;
    case Lighting::LightType::Spot:
        light.parameters = Lighting::SpotLight{position, direction, attenuation, innerAngleDegrees, outerAngleDegrees};
        break;
    }
}
}

// 创建面板并用完整默认参数初始化，注册结构体信号所需的元类型。
LightEditWidget::LightEditWidget(QWidget *parent) : QWidget(parent), ui(new Ui::LightEditWidget)
{
    ui->setupUi(this);
    qRegisterMetaType<Lighting::LightState>();
    initUI();
    setLightState(light_state_);
    initConnect();
}

// 释放生成的 UI 对象。
LightEditWidget::~LightEditWidget()
{
    delete ui;
}

// 创建类型、模式、数值编辑控件及错误提示。
void LightEditWidget::initUI()
{
    setWindowTitle(TR("Light settings"));
    // The .ui file places these named labels next to the opposite controls.
    ui->lightTypeLabel->setText(TR("Light mode"));
    ui->lightModeLabel->setText(TR("Light type"));

    // 枚举值保存在条目数据中，显示顺序不必与枚举值绑定。
    ui->lightTypeComboBox->addItem(TR("DirectionalLight"), static_cast<int>(Lighting::LightType::Directional));
    ui->lightTypeComboBox->addItem(TR("PointLight"), static_cast<int>(Lighting::LightType::Point));
    ui->lightTypeComboBox->addItem(TR("SpotLight"), static_cast<int>(Lighting::LightType::Spot));

    ui->lightModeComboBox->addItem(TR("SingleLight"), static_cast<int>(Lighting::LightMode::Single));
    ui->lightModeComboBox->addItem(TR("MultipleLights"), static_cast<int>(Lighting::LightMode::Multiple));
    const char *labels[] = {"Light position X",  "Light position Y",  "Light position Z", "Light direction X",
                            "Light direction Y", "Light direction Z", "Inner angle",      "Outer angle"};
    for (int i = 0; i < 8; ++i)
    {
        ui->gridLayout_2->addWidget(new QLabel(TR(labels[i]), this), i + 2, 0);
        values_[i] = new QDoubleSpinBox(this);
        values_[i]->setDecimals(3);
        values_[i]->setRange(i < 6 ? -10000.0 : 0.0, i < 6 ? 10000.0 : 89.999);
        values_[i]->setSingleStep(i < 6 ? 0.1 : 1.0);
        ui->gridLayout_2->addWidget(values_[i], i + 2, 1);
    }
    error_ = new QLabel(this);
    error_->setWordWrap(true);
    error_->setStyleSheet("color: red");
    ui->gridLayout_2->addWidget(error_, 10, 0, 1, 2);
}

// 将所有控件变化汇总为同一个完整参数提交入口。
void LightEditWidget::initConnect()
{
    connect(ui->lightTypeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &LightEditWidget::onPanelChanged);
    connect(ui->lightModeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &LightEditWidget::onPanelChanged);
    for (int i = 0; i < 8; ++i)
    {
        connect(values_[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this, i](double value) { onValueChanged(i, value); });
    }
}

// 更新模式和主灯类型，并提交整份状态供引擎校验。
void LightEditWidget::onPanelChanged()
{
    if (light_state_.lights.empty())
    {
        qWarning() << "Cannot edit a light state without a primary light";
        return;
    }

    light_state_.mode = static_cast<Lighting::LightMode>(ui->lightModeComboBox->currentData().toInt());
    auto &primary = light_state_.lights.front();
    const auto selectedType = static_cast<Lighting::LightType>(ui->lightTypeComboBox->currentData().toInt());
    changeLightType(primary, selectedType);
    refreshControls();
    emit sigUpdateLightState(light_state_);
}

// 回显引擎已接受的完整状态，阻断信号以免产生递归提交。
void LightEditWidget::setLightState(const Lighting::LightState &state)
{
    if (state.lights.empty())
    {
        qWarning() << "Cannot display a light state without a primary light";
        return;
    }
    light_state_ = state;
    refreshControls();
}

void LightEditWidget::refreshControls()
{
    const auto &primary = light_state_.lights.front();
    const auto type = std::holds_alternative<Lighting::DirectionalLight>(primary.parameters)
                          ? Lighting::LightType::Directional
                      : std::holds_alternative<Lighting::PointLight>(primary.parameters)
                          ? Lighting::LightType::Point
                          : Lighting::LightType::Spot;

    glm::vec3 position = Lighting::Defaults::kPrimaryPosition;
    glm::vec3 direction = Lighting::Defaults::kPrimaryDirection;
    float innerAngleDegrees = Lighting::Defaults::kInnerAngleDegrees;
    float outerAngleDegrees = Lighting::Defaults::kOuterAngleDegrees;
    if (const auto *point = std::get_if<Lighting::PointLight>(&primary.parameters))
    {
        position = point->position;
    }
    else if (const auto *spot = std::get_if<Lighting::SpotLight>(&primary.parameters))
    {
        position = spot->position;
        direction = spot->direction;
        innerAngleDegrees = spot->innerAngleDegrees;
        outerAngleDegrees = spot->outerAngleDegrees;
    }
    else
    {
        direction = std::get<Lighting::DirectionalLight>(primary.parameters).direction;
    }

    const QSignalBlocker typeBlock(ui->lightTypeComboBox), modeBlock(ui->lightModeComboBox);
    ui->lightTypeComboBox->setCurrentIndex(ui->lightTypeComboBox->findData(static_cast<int>(type)));
    ui->lightModeComboBox->setCurrentIndex(ui->lightModeComboBox->findData(static_cast<int>(light_state_.mode)));
    const float values[] = {position.x, position.y, position.z, direction.x,
                            direction.y, direction.z, innerAngleDegrees, outerAngleDegrees};
    for (int i = 0; i < 8; ++i)
    {
        const QSignalBlocker block(values_[i]);
        values_[i]->setValue(values[i]);
        values_[i]->setEnabled(i < 3   ? type != Lighting::LightType::Directional
                               : i < 6 ? type != Lighting::LightType::Point
                                       : type == Lighting::LightType::Spot);
    }
    error_->clear();
}

// 显示引擎拒绝草稿的原因，保留输入以便修正。
void LightEditWidget::showValidationError(const QString &message)
{
    error_->setText(message);
}

// 仅更新用户实际修改的字段，保留其他字段的完整精度。
void LightEditWidget::onValueChanged(int index, double value)
{
    if (light_state_.lights.empty())
    {
        qWarning() << "Cannot edit a light state without a primary light";
        return;
    }

    auto &parameters = light_state_.lights.front().parameters;
    if (index < 3)
    {
        if (auto *point = std::get_if<Lighting::PointLight>(&parameters))
        {
            point->position[index] = static_cast<float>(value);
        }
        else if (auto *spot = std::get_if<Lighting::SpotLight>(&parameters))
        {
            spot->position[index] = static_cast<float>(value);
        }
        else
        {
            return;
        }
    }
    else if (index < 6)
    {
        if (auto *directional = std::get_if<Lighting::DirectionalLight>(&parameters))
        {
            directional->direction[index - 3] = static_cast<float>(value);
        }
        else if (auto *spot = std::get_if<Lighting::SpotLight>(&parameters))
        {
            spot->direction[index - 3] = static_cast<float>(value);
        }
        else
        {
            return;
        }
    }
    else if (auto *spot = std::get_if<Lighting::SpotLight>(&parameters); spot && index == 6)
    {
        spot->innerAngleDegrees = static_cast<float>(value);
    }
    else if (auto *spot = std::get_if<Lighting::SpotLight>(&parameters); spot && index == 7)
    {
        spot->outerAngleDegrees = static_cast<float>(value);
    }
    else
    {
        return;
    }
    onPanelChanged();
}
