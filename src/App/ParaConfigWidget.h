#ifndef PARACONFIGWIDGET_H
#define PARACONFIGWIDGET_H
#include "../Common/OpengHearder.h"
#include <QWidget>
#include <QMouseEvent>
#include <QColorDialog>
#include <QTreeWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QSpacerItem>
#include "PropertyEditorWidget.h"
#include "LightEditWidget.h"
namespace Ui
{
class ParaConfigWidget;
}

class ParaConfigWidget : public QWidget
{
    Q_OBJECT

  public:
    explicit ParaConfigWidget(QWidget *parent = nullptr);
    ~ParaConfigWidget();
    void InitUI();
    void InitConnect();
    void addCollectionToTreewidget(const QString &item_text, bool isLight = false);
    void removeCollectionFromTreewidget(const QString &item_text);
    void updateTreewidgetItem(const QString &item_text);
    void setTransformData(const glm::vec3& position, const glm::mat4& rotation, const glm::vec3& scale);
    void clearTransformSelection();
    LightEditWidget *lightEditor() const
    {
        return light_edit_widget_;
    }
  signals:
    void sigUpdatePropertyToEngine(const Utils::Material &value);
    void sigSelectModel(const QString& model_name);
    void sigUpdateTransformToEngine(const glm::vec3& position, const glm::mat4& rotation, const glm::vec3& scale);
    // 将灯光编辑面板提交的配置转发给场景引擎。
    void sigUpdateLightToEngine(const Lighting::LightPanelData &data);
  private slots:
    void slotsTreeWidgetItemClicked(QTreeWidgetItem *item, int column);

  private:
    // 创建并布局集合树控件。
    void initCollectionWidget();
    void initTreewidget();
    // 创建材质与变换属性编辑区域。
    void initPropertyConfigWidget();
    QWidget *initToolButtons();
    // 根据当前选中项刷新属性编辑器内容。
    void updatePropertyEditorWidget();

  private:
    Ui::ParaConfigWidget *ui;
    QTreeWidget *collection_treewidget_;
    QTreeWidgetItem *treewidgetitem_;
    std::vector<QPushButton *> vec_toolbtns;

    QStackedWidget *stackwidget_;
    PropertyEditorWidget *property_editor_widget_;
    LightEditWidget *light_edit_widget_;
};

#endif // PARACONFIGWIDGET_H
