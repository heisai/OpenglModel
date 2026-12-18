# C++ 现代编程

## 用 `std::visit` 将光源参数映射为枚举

[光源配置](../src/Engine/Render/LightConfig.h) 用 `std::variant` 存储平行光、点光源或聚光灯的参数。[阴影渲染流程](../src/Engine/Renderables/ShadowRender/ShadowMapPass.cpp) 则用 `LightType` 选择对应的阴影实现。每种参数结构体通过静态常量 `type` 声明自己对应的枚举值，调用处不必逐个用 `std::holds_alternative` 判断。

下面是一个可独立使用的 C++20 最小示例，省略了位置、方向等成员：

```cpp
#include <type_traits>
#include <variant>

enum class LightType { Directional, Point, Spot };

struct DirectionalLight {
    static constexpr LightType type = LightType::Directional;
};

struct PointLight {
    static constexpr LightType type = LightType::Point;
};

struct SpotLight {
    static constexpr LightType type = LightType::Spot;
};

using LightParameters = std::variant<DirectionalLight, PointLight, SpotLight>;

LightType typeOf(const LightParameters& parameters)
{
    return std::visit([](const auto& arg) {
        using T = std::remove_cvref_t<decltype(arg)>;
        return T::type;
    }, parameters);
}

int main()
{
    LightParameters parameters = PointLight{};
    const auto key = typeOf(parameters);  // 得到 LightType::Point
    return key == LightType::Point ? 0 : 1;
}
```

### 为什么不能只用 `std::decay_t`？

`std::decay_t<decltype(parameters)>` 得到的是 `LightParameters`，也就是整个 `variant` 的类型。即使把里面的 `PointLight` 换成 `SpotLight`，变量的静态类型也不会变。

`std::visit` 根据 `variant` 当前保存的值调用 lambda。当保存的是点光源时，`arg` 的类型是 `const PointLight&`。这时 `std::remove_cvref_t<decltype(arg)>` 才能去掉 `const` 和引用，得到 `PointLight`，继而读取 `PointLight::type`。在这个例子里，换成 `std::decay_t<decltype(arg)>` 结果相同；C++20 的 `std::remove_cvref_t` 更准确地表达了这里只需要移除 `const` 和引用。

如果手里已经是具体的 `PointLight`，直接用 `PointLight::type` 即可，不需要 `std::visit`。这种映射也不依赖 `variant` 的类型顺序：新增一种光源却忘记定义 `type` 时，编译就会报错。