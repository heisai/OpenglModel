#ifndef LIGHTEDITWIDGET_H
#define LIGHTEDITWIDGET_H

#include <QWidget>
#include <QMetaType>
#include "../Engine/Render/LightConfig.h"

Q_DECLARE_METATYPE(Lighting::LightPanelData)

class QDoubleSpinBox;
class QLabel;

namespace Ui
{
class LightEditWidget;
}

class LightEditWidget : public QWidget
{
    Q_OBJECT

  public:
    // 创建灯光编辑面板并初始化控件与信号连接。
    explicit LightEditWidget(QWidget *parent = nullptr);
    // 释放界面资源。
    ~LightEditWidget();

    // 设置灯光编辑面板的控件布局和初始状态。
    void initUI();
    // 连接控件变更与面板数据更新信号。
    void initConnect();
    // 返回当前编辑控件对应的灯光配置。
    Lighting::LightPanelData panelData() const;
    // 用给定配置刷新所有灯光编辑控件。
    void setPanelData(const Lighting::LightPanelData &data);
    // 显示灯光配置校验失败的原因。
    void showValidationError(const QString &message);

  signals:
    // 用户修改灯光参数后发送新的面板配置。
    void sigUpdateLightPanel(const Lighting::LightPanelData &data);

  private slots:
    // 汇总控件状态并通知外部配置已更新。
    void onPanelChanged();

  private:
    // 更新指定输入框的值并触发面板变更处理。
    void onValueChanged(int index, double value);
    Ui::LightEditWidget *ui;
    QDoubleSpinBox *values_[8]{};
    QLabel *error_ = nullptr;
    Lighting::LightPanelData panel_data_;
};

#endif // LIGHTEDITWIDGET_H
