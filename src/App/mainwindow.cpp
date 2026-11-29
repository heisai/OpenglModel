#include "mainwindow.h"
#include "ui_mainwindow.h"
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    InitUI();
    InitConnect();
}

void MainWindow::InitUI()
{
    manage_engine_moudle_ = std::make_shared<ManageEngine>();
    ui->openGLWidget->BindManageEngine(manage_engine_moudle_);
    this->setWindowTitle(TR("OpenGL"));
    this->setMinimumSize(QSize(1240, 780));

    initMenuBar();
    initCenterWidget();
}

void MainWindow::InitConnect()
{
    for (auto action : this->findChildren<QAction *>())
    {
        connect(action, &QAction::triggered, this, &MainWindow::operatorModel, Qt::UniqueConnection);
    }

    // 模型选择变化时同步更新左侧集合树中的当前项。
    connect(manage_engine_moudle_.get(), &ManageEngine::selectModelSignals,
            [this](const QString model_uuid)
            {
                ui->widget->updateTreewidgetItem(model_uuid);
            });
    // 将属性面板提交的材质数据应用到场景引擎。
    connect(ui->widget, &ParaConfigWidget::sigUpdatePropertyToEngine,
            [this](const Utils::Material &material) { manage_engine_moudle_->setPropertyData(material); });
    connect(ui->widget, &ParaConfigWidget::sigSelectModel, manage_engine_moudle_.get(), &ManageEngine::selectModel);
    connect(ui->widget, &ParaConfigWidget::sigUpdateTransformToEngine, this,
            [this](const glm::vec3& position, const glm::mat4& rotation, const glm::vec3& scale)
            {
                manage_engine_moudle_->updateSelectedTransform(position, rotation, scale);
                ui->openGLWidget->update();
            });
    auto refreshTransform = [this]()
    {
        const auto data = manage_engine_moudle_->selectedTransform();
        if (data)
        {
            ui->widget->setTransformData(data->position_, data->rotation_, data->scale_);
        }
        else
        {
            ui->widget->clearTransformSelection();
        }
        ui->openGLWidget->update();
    };
    connect(manage_engine_moudle_.get(), &ManageEngine::selectedTransformChanged, this, refreshTransform);
    refreshTransform();
    // 将属性面板提交的灯光配置应用到场景引擎。
    connect(ui->widget, &ParaConfigWidget::sigUpdateLightToEngine, this,
            [this](const Lighting::LightPanelData &data)
            {
                if (manage_engine_moudle_->applyLightPanelData(data))
                {
                    ui->openGLWidget->update();
                }
            });
    auto refreshLight = [this]()
    { ui->widget->lightEditor()->setPanelData(manage_engine_moudle_->currentLightPanelData()); };
    connect(manage_engine_moudle_.get(), &ManageEngine::lightChanged, this, refreshLight);
    connect(manage_engine_moudle_.get(), &ManageEngine::lightEditRejected, ui->widget->lightEditor(),
            &LightEditWidget::showValidationError);
    refreshLight();
}

void MainWindow::initCollectionEngine()
{
    // 初始化场景中默认显示的网格、坐标轴和灯光对象。
    QString tree_item_name = manage_engine_moudle_->createModel(OperatorAction::CreatGrid);
    ui->widget->addCollectionToTreewidget(tree_item_name);
    // 创建网格并把它加入集合树。
    tree_item_name =manage_engine_moudle_->createModel(OperatorAction::CreatAxis);
    ui->widget->addCollectionToTreewidget(tree_item_name);
    // 创建坐标轴并把它加入集合树。
    tree_item_name = manage_engine_moudle_->createModel(OperatorAction::CreatLight);
    ui->widget->addCollectionToTreewidget(tree_item_name, true);
}

MainWindow::~MainWindow()
{
    ui->openGLWidget->makeCurrent();
    ui->openGLWidget->BindManageEngine(std::shared_ptr<ManageEngine>{});
    manage_engine_moudle_.reset();
    ui->openGLWidget->doneCurrent();
    delete ui;
}

void MainWindow::initMenuBar()
{
    addEngineMenu();
    addRenderMenu();
    addClearMenu();
}

void MainWindow::addEngineMenu()
{
    QAction *ring_action = new QAction(TR("ring"), ui->model_menu);
    ring_action->setObjectName(QString::number(static_cast<int>(OperatorAction::CreatTourse)));

    QAction *cube_action = new QAction(TR("cube"), ui->model_menu);
    cube_action->setObjectName(QString::number(static_cast<int>(OperatorAction::CreatCube)));

    QAction *cylinder_action = new QAction(TR("cylinder"), ui->model_menu);
    cylinder_action->setObjectName(QString::number(static_cast<int>(OperatorAction::CreatCyliner)));

    QAction *grid_action = new QAction(TR("grid"), ui->model_menu);
    grid_action->setObjectName(QString::number(static_cast<int>(OperatorAction::CreatGrid)));

    QAction *planet_action = new QAction(TR("Planet"), ui->model_menu);
    planet_action->setObjectName(QString::number(static_cast<int>(OperatorAction::CreatPlanet)));

    ui->model_menu->addAction(ring_action);
    ui->model_menu->addAction(cube_action);
    ui->model_menu->addAction(cylinder_action);
    ui->model_menu->addAction(grid_action);
    ui->model_menu->addAction(planet_action);
}

void MainWindow::addRenderMenu()
{

    QAction *sky_action = new QAction(TR("sky"), ui->render_menu);
    sky_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderSky)));

    QAction *inversion_action = new QAction(TR("Inversion"), ui->render_menu);
    inversion_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderInversion)));

    QAction *grayscale_action = new QAction(TR("Grayscale"), ui->render_menu);
    grayscale_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderGrayscale)));

    QAction *sharpen_action = new QAction(TR("Sharpen"), ui->render_menu);
    sharpen_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderSharpen)));

    QAction *blur_action = new QAction(TR("Blur"), ui->render_menu);
    blur_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderBlur)));

    QAction *detection_action = new QAction(TR("Detection"), ui->render_menu);
    detection_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderDetection)));

    QAction *blasting_action = new QAction(TR("Blasting"), ui->render_menu);
    blasting_action->setObjectName(QString::number(static_cast<int>(OperatorAction::RenderBlasting)));

    ui->render_menu->addAction(sky_action);
    ui->render_menu->addAction(inversion_action);
    ui->render_menu->addAction(grayscale_action);
    ui->render_menu->addAction(sharpen_action);
    ui->render_menu->addAction(blur_action);
    ui->render_menu->addAction(detection_action);
    ui->render_menu->addAction(blasting_action);
}

void MainWindow::addClearMenu()
{
    QAction *clear_model_action = new QAction(TR("model"), ui->clear_menu);
    clear_model_action->setObjectName(QString::number(static_cast<int>(OperatorAction::ClearCreatModel)));
    QAction *clear_sky_action = new QAction(TR("sky"), ui->clear_menu);
    clear_sky_action->setObjectName(QString::number(static_cast<int>(OperatorAction::ClearSkyBox)));

    QAction *clear_blasting_action = new QAction(TR("Blasting"), ui->render_menu);
    clear_blasting_action->setObjectName(QString::number(static_cast<int>(OperatorAction::ClearBlasting)));

    QAction *clear_render_action = new QAction(TR("Render"), ui->render_menu);
    clear_render_action->setObjectName(QString::number(static_cast<int>(OperatorAction::ClearRender)));

    ui->clear_menu->addAction(clear_model_action);
    ui->clear_menu->addAction(clear_sky_action);
    ui->clear_menu->addAction(clear_blasting_action);
    ui->clear_menu->addAction(clear_render_action);
}

void MainWindow::initCenterWidget()
{
    // this->horizontalLayout;
    QSplitter *splitterHorizontal = new QSplitter(Qt::Horizontal, nullptr);
    splitterHorizontal->addWidget(ui->openGLWidget);
    splitterHorizontal->addWidget(ui->widget);
    ui->horizontalLayout->addWidget(splitterHorizontal);
}

void MainWindow::operatorModel(bool checked)
{
    OperatorAction operator_action = static_cast<OperatorAction>(sender()->objectName().toInt());
    if (operator_action >= OperatorAction::ClearSkyBox && operator_action <= OperatorAction::ClearBlasting)
    {
        removeModel(operator_action);
    }
    else
    {
        createModel(operator_action);
    }
}

void MainWindow::createModel(OperatorAction type)
{
    ui->openGLWidget->makeCurrent();
    QString model_uuid = manage_engine_moudle_->createModel(type);

    manage_engine_moudle_->initializeGl();
    ui->openGLWidget->update();
    ui->openGLWidget->doneCurrent();
    LogInfo("create model type:{}", static_cast<int>(type));
    if (!model_uuid.isEmpty())
    {
        ui->widget->addCollectionToTreewidget(model_uuid, type == OperatorAction::CreatLight);
    }
}

void MainWindow::removeModel(OperatorAction type)
{
    ui->openGLWidget->makeCurrent();
    QString model_uuid = manage_engine_moudle_->removeModel(type);
    ui->openGLWidget->doneCurrent();
    if (!model_uuid.isEmpty())
    {
        ui->widget->removeCollectionFromTreewidget(model_uuid);
    }
}

void MainWindow::ChangeLightColorSlot(QColor color)
{
    // manage_engine_moudle_->ChangeLightColor(color.red()/255.0, color.green()/255.0, color.blue()/255.0);
}
