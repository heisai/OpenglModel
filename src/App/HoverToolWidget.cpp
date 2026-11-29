
#include "HoverToolWidget.h"


HoverToolWidget::HoverToolWidget(QWidget* parent)
	: QWidget(parent)
	, m_layout(new QVBoxLayout(this))
{
	initializeWidget();
	for (QPushButton* button : buttons_)
	{
		connect(button, &QPushButton::clicked, this, &HoverToolWidget::clieckButton,Qt::UniqueConnection);
	}
}



void HoverToolWidget::initializeWidget()
{
	
	m_layout->setContentsMargins(5, 5, 5, 5);
	m_layout->setSpacing(6);
	buttons_.emplace_back(new QPushButton(TR("Move"), this));
	buttons_.emplace_back(new QPushButton(TR("Rotate"), this));
	buttons_.emplace_back(new QPushButton(TR("Scale"), this));
	buttons_.emplace_back(new QPushButton(TR("Select"), this));
	int index = 0;
	for (QPushButton* button : buttons_)
	{
		button->setFixedSize(QSize(60, 35));
		button->setObjectName(QString::number(index));
		m_layout->addWidget(button);
		index++;
	}
	space_item_ = new QSpacerItem(0, 100, QSizePolicy::Minimum, QSizePolicy::Expanding);
	m_layout->addSpacerItem(space_item_);
	setLayout(m_layout);
	setFixedSize(QSize(70, 170));
	move(5, 5);
	setWindowFlags(Qt::FramelessWindowHint);  // 工具浮窗不显示系统标题栏。
	setAttribute(Qt::WA_OpaquePaintEvent, true);  // 由控件自行绘制背景，跳过默认背景清除。
	setAttribute(Qt::WA_TranslucentBackground);  // 允许工具浮窗背景透明。
}

HoverToolWidget::ModelState HoverToolWidget::getModelState() const
{
	return static_cast<ModelState>(model_state_);
}

void HoverToolWidget::clieckButton(bool clieck)
{
	model_state_ = sender()->objectName().toUInt();
	for (auto &button : buttons_)
	{
		if (button->objectName() == sender()->objectName())
		{
			button->setStyleSheet("QPushButton {"
				"    background-color: #C0C0C0;"  
				"    color: Black;"
				"    border-radius: 4px;"
				"}"
				"QPushButton:hover {"
				"    background-color: #F5F5F5;"  
				"}"
				"QPushButton:pressed {"
				"    background-color: #D3D3D3;"  
				"}");
		}
		else
		{
			button->setStyleSheet("QPushButton {"
				"    background-color: #FFFFFF;"  
				"    color: Black;"
				"    border-radius: 4px;"
				"}"
				"QPushButton:hover {"
				"    background-color: #F5F5F5;"  
				"}"
				"QPushButton:pressed {"
				"    background-color: #D3D3D3;"  
				"}");
		}
	}
}

void HoverToolWidget::paintEvent(QPaintEvent* event)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);  // 平滑绘制圆角边缘。
	painter.setPen(Qt::NoPen);  // 背景不绘制描边。
	painter.setBrush(QColor(169, 169, 169, 10));  // 使用低透明度灰色作为浮窗背景。
	painter.drawRoundedRect(this->rect(), 6, 6);  // 绘制圆角工具栏背景。
	QWidget::paintEvent(event);
}
