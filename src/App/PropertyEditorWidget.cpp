#include "PropertyEditorWidget.h"
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QSignalBlocker>
#include <glm/gtx/euler_angles.hpp>
#include <algorithm>
#include <limits>

PropertyEditorWidget::PropertyEditorWidget(QWidget *parent)
	: QWidget(parent),
	material_attrib_(std::make_unique<Utils::MaterialAttrib>())
{
	ui.setupUi(this);
	initUI();
	initConnect();
	initTransformControls();
}

namespace
{
// 每组（位置/旋转/缩放）的滑块整数编码：滑块值 = 实际值 * factor。
struct TransformGroupConfig
{
	double factor;
	double default_minimum;
	double default_maximum;
	double spin_minimum;
	double spin_maximum;
	double spin_step;
	int decimals;
};

constexpr std::array<TransformGroupConfig, 3> kTransformGroups = { {
	{ 1000.0, -5.0, 5.0, -100000.0, 100000.0, 0.01, 3 },
	{ 100.0, -180.0, 180.0, -360.0, 360.0, 0.1, 2 },
	{ 1000.0, 0.01, 5.0, 0.01, 100000.0, 0.01, 3 },
} };
}

void PropertyEditorWidget::initTransformControls()
{
	transform_sliders_ = { ui.horizontalSlider, ui.horizontalSlider_2, ui.horizontalSlider_3,
		ui.horizontalSlider_4, ui.horizontalSlider_5, ui.horizontalSlider_6,
		ui.horizontalSlider_8, ui.horizontalSlider_7, ui.horizontalSlider_9 };
	const std::array<QLabel*, 9> labels = { ui.label_14, ui.label_15, ui.label_16,
		ui.label_17, ui.label_18, ui.label_19, ui.label_20, ui.label_21, ui.label_22 };
	const std::array<QString, 3> tips = {
		tr("世界坐标位置，滑块精度 0.001；右侧数值框可直接输入或用滚轮/方向键按 0.01 微调"),
		tr("XYZ 欧拉角（度），滑块精度 0.01；右侧数值框可按 0.1 度微调"),
		tr("各轴缩放倍率，滑块精度 0.001，最小值 0.01；右侧数值框可按 0.01 微调")
	};
	for (std::size_t index = 0; index < transform_sliders_.size(); ++index)
	{
		const auto& config = kTransformGroups[index / 3];
		auto* slider = transform_sliders_[index];
		slider->setSingleStep(1);
		slider->setPageStep(static_cast<int>(config.factor * config.spin_step * 10.0));
		slider->setTracking(true);
		slider->setToolTip(tips[index / 3]);

		// 用可编辑数值框替换原只读标签，便于精确输入和细粒度调整。
		auto* spin = new QDoubleSpinBox(this);
		spin->setObjectName(QStringLiteral("transformSpinBox_%1").arg(index));
		spin->setDecimals(config.decimals);
		spin->setRange(config.spin_minimum, config.spin_maximum);
		spin->setSingleStep(config.spin_step);
		spin->setKeyboardTracking(false);
		spin->setAccelerated(true);
		spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
		spin->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		spin->setFixedWidth(80);
		spin->setToolTip(tips[index / 3]);
		labels[index]->parentWidget()->layout()->replaceWidget(labels[index], spin);
		labels[index]->hide();
		transform_spin_boxes_[index] = spin;

		connect(slider, &QSlider::valueChanged, this, [this, index](int value) {
			applyTransformValue(index, value / kTransformGroups[index / 3].factor);
		});
		connect(spin, &QDoubleSpinBox::valueChanged, this, [this, index](double value) {
			applyTransformValue(index, value);
		});
	}
	clearTransformSelection();
}

void PropertyEditorWidget::applyTransformValue(std::size_t index, double value)
{
	if (!has_transform_selection_) return;
	const int axis = static_cast<int>(index % 3);
	if (index < 3)
	{
		position_[axis] = static_cast<float>(value);
	}
	else if (index < 6)
	{
		rotation_degrees_[axis] = static_cast<float>(value);
		const auto angles = glm::radians(rotation_degrees_);
		rotation_ = glm::eulerAngleXYZ(angles.x, angles.y, angles.z);
	}
	else
	{
		scale_[axis] = static_cast<float>(std::max(value, kTransformGroups[2].spin_minimum));
	}
	updateTransformControls();
	emit sigUpdateTransformInfo(position_, rotation_, scale_);
}

void PropertyEditorWidget::setTransformData(const glm::vec3& position, const glm::mat4& rotation,
	const glm::vec3& scale)
{
	// 保留滑块当前的欧拉角表示，避免自身回显时跳到等价的另一组角度。
	if (!has_transform_selection_ || rotation != rotation_)
	{
		glm::vec3 angles;
		glm::extractEulerAngleXYZ(rotation, angles.x, angles.y, angles.z);
		rotation_degrees_ = glm::degrees(angles);
	}
	position_ = position;
	rotation_ = rotation;
	scale_ = scale;
	has_transform_selection_ = true;
	updateTransformControls();
}

void PropertyEditorWidget::clearTransformSelection()
{
	has_transform_selection_ = false;
	position_ = glm::vec3(0.0f);
	rotation_degrees_ = glm::vec3(0.0f);
	rotation_ = glm::mat4(1.0f);
	scale_ = glm::vec3(1.0f);
	updateTransformControls();
}

void PropertyEditorWidget::updateTransformControls()
{
	const std::array<glm::vec3, 3> components = { position_, rotation_degrees_, scale_ };
	for (std::size_t index = 0; index < transform_sliders_.size(); ++index)
	{
		const auto group = index / 3;
		const auto& config = kTransformGroups[group];
		const float value = components[group][static_cast<int>(index % 3)];
		// 外部拖拽或滚轮操作可以超出默认范围；回显时扩展范围而不修改模型。
		const int sliderValue = qRound(std::clamp(static_cast<double>(value) * config.factor,
			static_cast<double>(std::numeric_limits<int>::min() + 1),
			static_cast<double>(std::numeric_limits<int>::max() - 1)));
		auto* slider = transform_sliders_[index];
		const QSignalBlocker blocker(slider);
		slider->setRange(std::min(qRound(config.default_minimum * config.factor), sliderValue),
			std::max(qRound(config.default_maximum * config.factor), sliderValue));
		slider->setValue(sliderValue);
		slider->setEnabled(has_transform_selection_);

		auto* spin = transform_spin_boxes_[index];
		const QSignalBlocker spinBlocker(spin);
		spin->setRange(std::min(config.spin_minimum, static_cast<double>(value)),
			std::max(config.spin_maximum, static_cast<double>(value)));
		spin->setValue(value);
		spin->setEnabled(has_transform_selection_);
		spin->setSpecialValueText(has_transform_selection_ ? QString() : QStringLiteral("--"));
		if (!has_transform_selection_)
		{
			spin->setValue(spin->minimum());
		}
	}
}

void PropertyEditorWidget::initUI()
{
	// 添加材质（key 需与 Translator / Utils::MaterialAttrib 中保持一致）

	// --- 宝石类（Gemstones） ---
	ui.MaterialComBox->addItem(TR("emerald"));
	ui.MaterialComBox->addItem(TR("jade"));
	ui.MaterialComBox->addItem(TR("obsidian"));
	ui.MaterialComBox->addItem(TR("pearl"));
	ui.MaterialComBox->addItem(TR("ruby"));
	ui.MaterialComBox->addItem(TR("turquoise"));

	// --- 金属类（Metals） ---
	ui.MaterialComBox->addItem(TR("brass"));
	ui.MaterialComBox->addItem(TR("bronze"));
	ui.MaterialComBox->addItem(TR("chrome"));
	ui.MaterialComBox->addItem(TR("copper"));
	ui.MaterialComBox->addItem(TR("gold"));
	ui.MaterialComBox->addItem(TR("silver"));

	// --- 塑料类（Plastics） ---
	ui.MaterialComBox->addItem(TR("black_plastic"));
	ui.MaterialComBox->addItem(TR("cyan_plastic"));
	ui.MaterialComBox->addItem(TR("green_plastic"));
	ui.MaterialComBox->addItem(TR("red_plastic"));
	ui.MaterialComBox->addItem(TR("white_plastic"));
	ui.MaterialComBox->addItem(TR("yellow_plastic"));

	// --- 橡胶类（Rubbers） ---
	ui.MaterialComBox->addItem(TR("black_rubber"));
	ui.MaterialComBox->addItem(TR("cyan_rubber"));
	ui.MaterialComBox->addItem(TR("green_rubber"));
	ui.MaterialComBox->addItem(TR("red_rubber"));
	ui.MaterialComBox->addItem(TR("white_rubber"));
	ui.MaterialComBox->addItem(TR("yellow_rubber")); 

		// 设置默认光照模型
	ui.LightModelCombox->addItem(TR("phone"));	//phone 光照模型
	ui.LightModelCombox->addItem(TR("blinn"));		//blinn 光照模型


	// 设置材质表面的正面与背面渲染模式。
	ui.RenderCombox->addItem(TR("double_render"));	// 双面均参与渲染。
	ui.RenderCombox->addItem(TR("single_render"));		// 仅渲染正面。
	ui.RenderCombox->addItem(TR("discard_render"));		// 不渲染该表面。

	auto* diffuseTextureLabel = new QLabel(tr("漫反射贴图"), this);
	diffuse_texture_path_edit_ = new QLineEdit(this);
	diffuse_texture_path_edit_->setReadOnly(true);
	diffuse_texture_browse_button_ = new QPushButton(tr("选择..."), this);
	diffuse_texture_clear_button_ = new QPushButton(tr("清除"), this);
	auto* diffuseTextureLayout = new QHBoxLayout();
	diffuseTextureLayout->addWidget(diffuse_texture_path_edit_);
	diffuseTextureLayout->addWidget(diffuse_texture_browse_button_);
	diffuseTextureLayout->addWidget(diffuse_texture_clear_button_);
	ui.gridLayout->addWidget(diffuseTextureLabel, 13, 0);
	ui.gridLayout->addLayout(diffuseTextureLayout, 13, 1);

	auto* specularTextureLabel = new QLabel(tr("镜面贴图"), this);
	specular_texture_path_edit_ = new QLineEdit(this);
	specular_texture_path_edit_->setReadOnly(true);
	specular_texture_browse_button_ = new QPushButton(tr("选择..."), this);
	specular_texture_clear_button_ = new QPushButton(tr("清除"), this);
	auto* specularTextureLayout = new QHBoxLayout();
	specularTextureLayout->addWidget(specular_texture_path_edit_);
	specularTextureLayout->addWidget(specular_texture_browse_button_);
	specularTextureLayout->addWidget(specular_texture_clear_button_);
	ui.gridLayout->addWidget(specularTextureLabel, 14, 0);
	ui.gridLayout->addLayout(specularTextureLayout, 14, 1);
}

void PropertyEditorWidget::initConnect()
{
	//更新材质属性
	connect(ui.MaterialComBox, &QComboBox::currentTextChanged, this, [this](const QString& text) {
		Utils::Material material_value = material_attrib_->getMaterial(text);
		material_value.light_model_type_ = ui.LightModelCombox->currentIndex();
		material_value.render_type_ = ui.RenderCombox->currentIndex();
		material_value.diffuse_texture_path_ = diffuse_texture_path_;
		material_value.specular_texture_path_ = specular_texture_path_;
		emit sigUpdatePropertyInfo(material_value);
	});
	//更新光照模型属性
	connect(ui.LightModelCombox, &QComboBox::currentIndexChanged, this, [this](const int &value) {
		QString text = ui.MaterialComBox->currentText();
		 Utils::Material material_value = material_attrib_->getMaterial(text);
		 material_value.light_model_type_ = value;
		 material_value.render_type_ = ui.RenderCombox->currentIndex();
		 material_value.diffuse_texture_path_ = diffuse_texture_path_;
		 material_value.specular_texture_path_ = specular_texture_path_;
		emit sigUpdatePropertyInfo(material_value);
		});

	//更新光照模型属性
	connect(ui.RenderCombox, &QComboBox::currentIndexChanged, this, [this](const int& value) {
		Utils::Material material_value = getPropertyInfo();
		material_value.light_model_type_ = ui.LightModelCombox->currentIndex();
		material_value.render_type_ = value;
		emit sigUpdatePropertyInfo(material_value);
		});

	connect(diffuse_texture_browse_button_, &QPushButton::clicked, this, [this]() {
		const QString path = QFileDialog::getOpenFileName(
			this, tr("Select diffuse texture"), QString(),
			tr("Image files (*.png *.jpg *.jpeg *.bmp *.tga *.gif);;All files (*)"));
		if (path.isEmpty()) return;
		diffuse_texture_path_ = std::filesystem::path(path.toStdWString());
		diffuse_texture_path_edit_->setText(path);
		emit sigUpdatePropertyInfo(getPropertyInfo());
	});
	connect(diffuse_texture_clear_button_, &QPushButton::clicked, this, [this]() {
		diffuse_texture_path_.reset();
		diffuse_texture_path_edit_->clear();
		emit sigUpdatePropertyInfo(getPropertyInfo());
	});
	connect(specular_texture_browse_button_, &QPushButton::clicked, this, [this]() {
		const QString path = QFileDialog::getOpenFileName(
			this, tr("Select specular texture"), QString(),
			tr("Image files (*.png *.jpg *.jpeg *.bmp *.tga *.gif);;All files (*)"));
		if (path.isEmpty()) return;
		specular_texture_path_ = std::filesystem::path(path.toStdWString());
		specular_texture_path_edit_->setText(path);
		emit sigUpdatePropertyInfo(getPropertyInfo());
	});
	connect(specular_texture_clear_button_, &QPushButton::clicked, this, [this]() {
		specular_texture_path_.reset();
		specular_texture_path_edit_->clear();
		emit sigUpdatePropertyInfo(getPropertyInfo());
	});
}

Utils::Material PropertyEditorWidget::getPropertyInfo()
{
	QString text = ui.MaterialComBox->currentText();
	Utils::Material material_value = material_attrib_->getMaterial(text);
	material_value.light_model_type_ = ui.LightModelCombox->currentIndex();
	material_value.render_type_ = ui.RenderCombox->currentIndex();
	material_value.diffuse_texture_path_ = diffuse_texture_path_;
	material_value.specular_texture_path_ = specular_texture_path_;
	return material_value;
}

	
