#pragma once

#include <QWidget>
#include <memory>
#include <optional>
#include <filesystem>
#include <array>
#include "ui_PropertyEditorWidget.h"
#include"../Common/Translator.h"
#include"../Common/Utils.h"
#include<QDebug>

class QLineEdit;
class QPushButton;
class QSlider;
class QDoubleSpinBox;

class PropertyEditorWidget : public QWidget
{
    Q_OBJECT

public:
    PropertyEditorWidget(QWidget *parent = nullptr);
    ~PropertyEditorWidget() = default;

    void initUI();
    void initConnect();
    Utils::Material getPropertyInfo();
    void setTransformData(const glm::vec3& position, const glm::mat4& rotation, const glm::vec3& scale);
    void clearTransformSelection();
signals:
    void sigUpdatePropertyInfo(const Utils::Material& value);
    void sigUpdateTransformInfo(const glm::vec3& position, const glm::mat4& rotation, const glm::vec3& scale);

private:
    void initTransformControls();
    void applyTransformValue(std::size_t index, double value);
    void updateTransformControls();

    Ui::PropertyEditorWidgetClass ui;
    std::array<QSlider*, 9> transform_sliders_{};
    std::array<QDoubleSpinBox*, 9> transform_spin_boxes_{};
    glm::vec3 position_{0.0f};
    glm::vec3 rotation_degrees_{0.0f};
    glm::mat4 rotation_{1.0f};
    glm::vec3 scale_{1.0f};
    bool has_transform_selection_ = false;
    std::unique_ptr<Utils::MaterialAttrib> material_attrib_;
    std::optional<std::filesystem::path> diffuse_texture_path_;
    std::optional<std::filesystem::path> specular_texture_path_;
    QLineEdit* diffuse_texture_path_edit_ = nullptr;
    QLineEdit* specular_texture_path_edit_ = nullptr;
    QPushButton* diffuse_texture_browse_button_ = nullptr;
    QPushButton* diffuse_texture_clear_button_ = nullptr;
    QPushButton* specular_texture_browse_button_ = nullptr;
    QPushButton* specular_texture_clear_button_ = nullptr;
};

