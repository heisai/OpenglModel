#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include"../Engine/Scene/ManageEngine.h"
#include<QDockWidget>
#include<QSplitter>
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    void InitUI();
    void InitConnect();
	void initCollectionEngine();
    ~MainWindow();
private:
    // 创建并配置菜单栏中的各个菜单。
    void initMenuBar();
    // 添加几何模型创建菜单项。
    void addEngineMenu();
    // 添加屏幕效果菜单项。
    void addRenderMenu();
	// 添加模型、天空盒和渲染效果的清理菜单项。
	void addClearMenu();

    // 将视口和参数面板放入水平分割布局。
    void initCenterWidget();
private slots:
    // 根据触发菜单项分派创建或清理操作。
    void operatorModel(bool checked);
    // 在 OpenGL 上下文中创建模型并同步到集合树。
    void createModel(OperatorAction type);
    // 从场景中移除模型并同步更新集合树。
    void removeModel(OperatorAction type);

    void ChangeLightColorSlot(QColor color);
private:
    Ui::MainWindow *ui;
    std::shared_ptr<ManageEngine>manage_engine_moudle_;
  

   
};
#endif // MAINWINDOW_H
