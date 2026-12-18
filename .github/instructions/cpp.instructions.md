---
applyTo: "**/*.{h,hpp,cpp,cc,cxx}"
---

# C++ 编码约定

## 语言与标准
- 使用 C++20（项目已启用），优先使用标准库，不引入新的第三方依赖。
- 优先使用现代 C++ 特性：`auto`（类型明显时）、范围 for、结构化绑定、`constexpr`、`std::optional`、`std::variant`、`std::array`、`std::string_view`。
- 禁止裸 `new`/`delete`：独占所有权用 `std::unique_ptr`，共享所有权用 `std::shared_ptr`，非拥有的观察者用裸指针或引用。
- 虚函数重写必须写 `override`，不再被继承的类加 `final`。
- 单参数构造函数加 `explicit`。
- 只读参数用 `const&` 传递，不修改成员的方法标记 `const`。
- 用 `enum class` 代替普通枚举。

## 注释与日志
- 新增或修改的代码注释必须使用简体中文；必要的技术术语和代码标识符可保留原文。
- 日志输出文本（如 `LogInfo`）必须使用英文。

## 命名规范（约束新增代码，不主动重命名已有代码）
- 类名：大驼峰，如 `ShadowMapPass`。
- 私有成员变量：小写下划线并带尾部下划线，如 `cube_fbo_`、`active_shadow_`。
- 新增函数：小驼峰，如 `bindDepthTexture`。
- 常量：使用 `constexpr`，命名如 `kShadowMapUnit`。

## OpenGL 约定
- 调用 GL 函数前确保存在当前上下文（`QOpenGLContext::currentContext()`）。
- 修改 FBO、纹理、视口等全局状态后恢复之前的绑定。
- GL 资源在 `releaseGL()` 中释放，释放后把句柄置 0。
- 纹理单元号统一定义为常量，不在多处写死数字。
- 设置 uniform 前确保对应 shader 已经 `bind()`。

## 架构约定
- 阴影实现继承 `ShadowBase`，由 `ShadowMapPass` 统一管理；新增光源类型只注册新的实现，不改 `ManageEngine`。
- 光源空间矩阵由各阴影实现在 `prepare()` 中计算，外部不直接设置。

## 修改原则
- 只做与需求相关的最小修改，不顺手重构无关代码。
- 修改后必须能通过 CMake/MSVC 编译。
- 仅讨论或咨询的问题不要直接改代码，先给出方案。
- 避免对刚创建且契约保证有效的对象或状态重复判空、判零；在可能失败的操作边界检查一次实际结果，并提供明确错误处理。
- 不以重复的前置检查代替结果校验。例如创建 shader program 后直接检查句柄和链接状态；无需额外检查其源码字符串是否为空。
