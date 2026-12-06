# 灯光与世界坐标（P0、P1、P2.1）

## 范围与数据流

已实现 P0（统一世界坐标与灯光同步）、P1（独立持久变换与拖动）、P2.1（数值编辑和双向回显）。未实现 P2.2 的 XYZ 轴拾取与约束拖拽，也未实现 P3 的强度调优、体积光。

![灯界面、场景状态与着色器关系](LightCoordinates-P0-P2.1.svg)

图中 ManageEngine 是状态中心：界面提交完整 `LightState`，通过校验后整体替换引擎状态并更新可见灯体；拖动、旋转灯体更新相同状态；每次变化发出 `lightChanged`，界面用 `QSignalBlocker` 回显。渲染只读取 `LightState`，所有物体使用同一份场景灯光数据。

## 面板参数与统一状态

`Lighting::LightState` 是界面、引擎、着色器和阴影共用的数据结构，包含场景模式和灯光列表。`LightEditWidget` 持有该结构的编辑副本；任一控件变化都会通过 `sigUpdateLightState(state)` 提交整份状态。引擎通过 `applyLightState(state)` 校验后整体应用，失败时保持当前引擎状态并发出 `lightEditRejected(message)`。窗口通过 `lightState()` 获取已接受状态并回显。

每盏 `Light` 保存公共颜色、启用状态和一个 `std::variant` 参数。平行光、点光、聚光分别使用 `DirectionalLight`、`PointLight`、`SpotLight`；衰减只属于点光和聚光。场景不再分别保存面板数据、衰减副本和同步后的 `LightConfig`，`syncLight()` 只更新可见灯体，不复制光源参数。

面板只编辑 `lights[0]`，但提交完整 `LightState`，因此其他灯和公共属性会随草稿一起保留。切换类型会创建新 variant 分支，并尽量迁移新类型也支持的位置、方向及衰减；不支持的旧类型参数不会缓存，例如离开聚光灯后再切回时，原聚光角度不会保留。其余灯的预设不受类型切换影响。

默认位置、方向和角度在 `Lighting::Defaults` 统一定义；多灯聚光预设保留原来的 `(1.2,2,2)` 和 `(-1.2,-2,-2)`。材质 ambient 中恰好相同的数字不是坐标，不与灯位置常量合并。现有 GLM 配置的向量构造不支持常量表达式，向量默认值使用 `inline const`，标量角度使用 `inline constexpr`。

面板保留未舍入的状态草稿，数值控件仅更新用户实际编辑的字段，避免改一个分量时将其他分量截断到三位小数。拖动和旋转更新同一份引擎状态，再阻断信号回显，不递归提交。

## 坐标与交互

场景对象保存独立的位置、旋转、缩放，并按 `T * R * S` 生成模型矩阵；共享视图初始相机位于世界坐标 `(0,0,5)`，透视投影纵横比随有效视口更新。鼠标移动反投影起点和当前鼠标坐标到对象原始深度平面，保留抓取偏移与 Z；旋转以拖拽起点为基准，Ctrl+滚轮缩放当前选中对象。绘制不再修改对象状态。地面默认保持水平；天空盒去掉视图平移。世界坐标用于片元位置、法线、相机和灯光，所有对象接收同一份灯配置。

```text
Model = Translate(position) * Rotation * Scale
FragPosWorld = Model * vertexLocal
ClipPosition = Projection * View * Model * vertexLocal
CameraWorld = inverse(View)[3].xyz
SurfaceToPointLight = LightPositionWorld - FragPosWorld
```

`MvpData::model_` 现在包含物体平移、旋转、缩放，`view_` 只表示相机，不再当作物体偏移；因此 `model_[3].xyz` 表示模型原点的世界位置。移动灯体修改其位置与 Model，并同步点光、聚光的世界位置，无需改写顶点缓冲。旧的“灯偏移减物体偏移”补偿已删除，摄像机位置不随灯移动。初始相机 Z=5，物体默认 Z=0，选中后不会被强制搬到 Z=-12。

灯体平移更新点光和聚光的位置；旋转更新平行光和聚光的传播方向。平行光的可视灯体使用固定标记位置，不把标记位置误当作平行光参数。灯参数变更会同步灯体；灯体交互会通知面板，回显时阻断信号。单灯／多灯模式不会删除其余预设。当前面板只编辑第一盏灯，多灯模式中的其他灯仍为预设；不是多灯编辑器。平行光只使用方向，点光使用位置和衰减，聚光使用位置、方向、衰减及内外角。方向不能为零，衰减必须有限、非负且不全为零；角度须满足 `0 ≤ 内角 < 外角 < 90°`；无效输入显示错误且不提交。

网格应用模型矩阵；爆炸偏移在世界空间计算；实例渲染、拾取和描边使用对象矩阵乘实例矩阵。坐标轴跟随选中对象，不支持单轴拾取或约束拖拽（P2.2）；本次不包括 P3 体积光或调优。

## 修改文件与关键注释

| 文件（均位于 src 下，文档除外） | 修改点 |
| --- | --- |
| Engine\Renderables\Graphics.h | 独立 position、rotation、scale；rebuildModel 只从分量生成矩阵，防止重复缩放 |
| Engine\Render\LightConfig.h | 统一 LightState、三种类型参数和多灯预设 |
| Engine\Scene\ManageEngine.h / .cpp | 共享 View/Projection；world-space 灯状态、整份状态校验、syncLight、灯旋转增量、轴跟随 |
| App\CustomOpenglWidget.h / .cpp | 移除 paintGL 状态写入；拖拽起点快照、深度反投影、对象独立缩放 |
| App\LightEditWidget.h / .cpp | 完整 LightState 草稿、8 个数值控件、类型适用性、错误提示、阻断回显信号 |
| App\ParaConfigWidget.h / .cpp | 获取灯编辑器；固定灯树节点保存类型标记，不通过名称前缀猜测 |
| App\mainwindow.cpp | 界面参数写入引擎；lightChanged 回显；选中实际灯体打开灯面板 |
| Common\Translator.cpp | 新控件和错误提示的翻译 |
| Engine\Renderables\GridModel\grid_vertex.vert | Model 参与世界位置与逆转置法线计算 |
| Engine\Renderables\CubeMapsModel\CubeMapsModel.cpp | 天空盒移除相机平移而不是固定 +10 补偿 |
| Engine\Renderables\PlanteModel\PlanetModel.h / .cpp / vertex_shader.vert | 父 Model 与实例矩阵组合；实例描边和拾取保持一致 |
| Engine\Renderables\GeneralModel\ScreenRenderModel.h / .cpp | 非索引网格与实例绘制/拾取支持；拾取时禁用模板干扰并恢复 |
| Engine\Renderables\GeneralModel\pick_vertex.vs / stencil_vertex.vs | 按开关使用实例矩阵 |
| Engine\Renderables\GeneralModel\geometry_shader.geom | 爆炸偏移使用一致世界坐标，再做投影 |
| Doc\LightCoordinates-P0-P2.1.md / .svg | 修改说明、坐标公式和可直接显示的关系图 |

关键代码注释解释了 Model 不从旧矩阵累加、平移不重定向灯、反投影保留抓取偏移、统一世界灯配置以及回显信号阻断。未重写已有乱码注释和无关文件。

## 使用与回归检查

1. 点击灯体或树中的灯节点，打开灯参数面板；按灯类型启用位置、方向和聚光角度。
2. 输入位置 XYZ，确认灯体位置和场景照明同步改变。
3. 拖动灯体，确认位置回显且方向不变；切换旋转工具，确认方向回显改变。
4. 切换点光、平行光、聚光与单灯/多灯，确认 variant 类型、参数迁移和其余预设符合预期；离开聚光类型后不承诺保留其专属角度。
5. 分别拖动、旋转、缩放不同物体，再反复选中，确认没有跳到固定 Z 或继承上个物体缩放。
6. 调整窗口比例；检查网格、天空盒、实例模型和描边。XYZ 轴当前只是跟随显示，不能独立拾取。

## 翻译修复

灯光位置 XYZ、方向 XYZ、内外锥角和非法参数提示使用 `Translator` 上下文的正式中英文 TS 条目，并生成到可执行文件旁的 `translations` 目录。删除根据旧标签是否翻译来猜测语言的中文字符串覆盖逻辑，避免源文件编码导致乱码。新增翻译须更新 TS 并重新生成 QM，运行中的界面需要重启才能加载新目录。

会话验证加载实际生成的 QM，逐一比较 8 个真实 QLabel 的完整中文文本，以及触发非法角度后的中文提示；也验证未加载目录时的英文回退和英文角度单位。

## 统一 LightState 后的构建验证

统一 `LightState` 后，CMake Tools 构建通过。运行时 UI、阴影和实际 GPU uniform 尚未在本次修改后重新进行交互验证。

以下会话测试记录针对此前采用 `LightPanelData` 和独立渲染配置的版本，不代表当前结构的运行时验证；其中“类型切换保留全部专属字段”的结论不适用于当前 `std::variant` 方案。当前切换类型会迁移兼容字段，但不会缓存离开类型后的专属参数。

旧版会话测试 `session-state\files\light-panel-test` 输出 `All light panel checks passed`，曾覆盖整份提交、输入校验、Qt 信号回显、变换交互及 GPU uniform。该测试源代码不属于仓库持久化测试，本次没有用它验证新的数据结构。

## 前期坐标重构验证记录

前期 Visual Studio 工作区构建 `run_build`：成功；`git diff --check`：通过。

实际调用 `paintGl` 后读取两个不同平移物体与地面着色器的 GPU uniform：三个程序均链接成功，收到的位置完全等于同一世界灯位置，方向完全等于同一聚光方向，没有物体相关偏移或重新瞄准；灯体颜色拾取也通过。会话检查最终输出 `All checks passed`。

上述自动检查不等同于交互视觉验收；尚需在目标显卡和 DPI 环境手工检查光照外观、实际鼠标事件交互、地面、天空盒、实例描边及后处理。项目无本次任务专用的持久化自动测试工程；验证源代码保存在 `session-state\files\light-test`，不参与发布，临时构建产物已清理。
