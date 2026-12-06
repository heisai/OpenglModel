#include "Translator.h"
#include <fstream>
#include <sstream>
#include <algorithm>

Translator &Translator::getInstance()
{
    static Translator instance;
    instance.translator_map_["cube"] = tr("cube");
    instance.translator_map_["ring"] = tr("ring");
    instance.translator_map_["sky"] = tr("sky");
    instance.translator_map_["model"] = tr("model");
    instance.translator_map_["clear_sky"] = tr("clear_sky");
    instance.translator_map_["cylinder"] = tr("cylinder");
    instance.translator_map_["grid"] = tr("grid");
    instance.translator_map_["Planet"] = tr("Planet"); // 行星模型菜单项。

    instance.translator_map_["Move"] = tr("Move"); // 平移工具标签。
    instance.translator_map_["Rotate"] = tr("Rotate");
    instance.translator_map_["Scale"] = tr("Scale");
    instance.translator_map_["Select"] = tr("Select"); // 选择工具标签。
    instance.translator_map_["OpenGL"] = tr("OpenGL"); // OpenGL

    instance.translator_map_["Inversion"] = tr("Inversion"); // 反色后处理效果。
    instance.translator_map_["Grayscale"] = tr("Grayscale"); // 灰度后处理效果。
    instance.translator_map_["Sharpen"] = tr("Sharpen");     // 锐化后处理效果。
    instance.translator_map_["Blur"] = tr("Blur");           // 模糊后处理效果。
    instance.translator_map_["Detection"] = tr("Detection"); // 边缘检测后处理效果。
    instance.translator_map_["Blasting"] = tr("Blasting");   // 爆炸效果开关。

    // 场景集合树中的类别和对象名称。
    instance.translator_map_["SecenCollection"] = tr("SecenCollection"); // 场景集合面板标题。
    instance.translator_map_["Collection"] = tr("Collection");           // 集合节点名称。
    instance.translator_map_["Camera"] = tr("Camera");                   // 相机对象名称。
    instance.translator_map_["Light"] = tr("Light");                     // 灯光对象名称。
    // 属性面板各分区标题。
    instance.translator_map_["Tool"] = tr("Tool");             // 工具分区。
    instance.translator_map_["Render"] = tr("Render");         // 渲染分区。
    instance.translator_map_["WorldSpace"] = tr("WorldSpace"); // 世界空间分区。
    instance.translator_map_["Material"] = tr("Material");     // 材质分区。
    instance.translator_map_["Object"] = tr("Object");         // 对象分区。
    instance.translator_map_["Output"] = tr("Output");         // 输出分区。

    // 宝石类材质名称。
    instance.translator_map_["emerald"] = tr("emerald");     // 祖母绿。
    instance.translator_map_["jade"] = tr("jade");           // 玉石。
    instance.translator_map_["obsidian"] = tr("obsidian");   // 黑曜石。
    instance.translator_map_["pearl"] = tr("pearl");         // 珍珠。
    instance.translator_map_["ruby"] = tr("ruby");           // 红宝石。
    instance.translator_map_["turquoise"] = tr("turquoise"); // 绿松石。

    // 金属类材质名称。
    instance.translator_map_["brass"] = tr("brass");   // 黄铜。
    instance.translator_map_["bronze"] = tr("bronze"); // 青铜。
    instance.translator_map_["chrome"] = tr("chrome"); // 铬。
    instance.translator_map_["copper"] = tr("copper"); // 铜。
    instance.translator_map_["gold"] = tr("gold");     // 黄金。
    instance.translator_map_["silver"] = tr("silver"); // 白银。

    // 塑料类材质名称。
    instance.translator_map_["black_plastic"] = tr("black_plastic");   // 黑色塑料。
    instance.translator_map_["cyan_plastic"] = tr("cyan_plastic");     // 青色塑料。
    instance.translator_map_["green_plastic"] = tr("green_plastic");   // 绿色塑料。
    instance.translator_map_["red_plastic"] = tr("red_plastic");       // 红色塑料。
    instance.translator_map_["white_plastic"] = tr("white_plastic");   // 白色塑料。
    instance.translator_map_["yellow_plastic"] = tr("yellow_plastic"); // 黄色塑料。

    // 橡胶类材质名称。
    instance.translator_map_["black_rubber"] = tr("black_rubber");   // 黑色橡胶。
    instance.translator_map_["cyan_rubber"] = tr("cyan_rubber");     // 青色橡胶。
    instance.translator_map_["green_rubber"] = tr("green_rubber");   // 绿色橡胶。
    instance.translator_map_["red_rubber"] = tr("red_rubber");       // 红色橡胶。
    instance.translator_map_["white_rubber"] = tr("white_rubber");   // 白色橡胶。
    instance.translator_map_["yellow_rubber"] = tr("yellow_rubber"); // 黄色橡胶。

    // 光照模型及表面类型名称。
    instance.translator_map_["phone"] = tr("phone"); // Phong 光照模型。
    instance.translator_map_["blinn"] = tr("blinn"); // Blinn-Phong 光照模型。
    instance.translator_map_["floor"] = tr("floor"); // 地面对象。

    // 材质表面的剔除与渲染模式名称。
    instance.translator_map_["single_render"] = tr("single_render");   // 单面渲染。
    instance.translator_map_["double_render"] = tr("double_render");   // 双面渲染。
    instance.translator_map_["discard_render"] = tr("discard_render"); // 丢弃表面。

    // 灯光类型、模式和设置面板文案。
    instance.translator_map_["DirectionalLight"] = tr("DirectionalLight"); // 平行光类型。
    instance.translator_map_["PointLight"] = tr("PointLight");             // 点光源类型。
    instance.translator_map_["SpotLight"] = tr("SpotLight");               // 聚光灯类型。
    instance.translator_map_["SingleLight"] = tr("SingleLight");           // 单灯光模式。
    instance.translator_map_["MultipleLights"] = tr("MultipleLights");     // 多灯光模式。
    instance.translator_map_["Light settings"] = tr("Light settings");     // 灯光设置分区标题。
    instance.translator_map_["Light type"] = tr("Light type");             // 灯光类型字段标题。
    instance.translator_map_["Light mode"] = tr("Light mode");             // 灯光模式字段标题。

    instance.translator_map_["Light position X"] = tr("Light position X");
    instance.translator_map_["Light position Y"] = tr("Light position Y");
    instance.translator_map_["Light position Z"] = tr("Light position Z");
    instance.translator_map_["Light direction X"] = tr("Light direction X");
    instance.translator_map_["Light direction Y"] = tr("Light direction Y");
    instance.translator_map_["Light direction Z"] = tr("Light direction Z");
    instance.translator_map_["Inner angle"] = tr("Inner angle");
    instance.translator_map_["Outer angle"] = tr("Outer angle");
    instance.translator_map_["Invalid light type or mode"] = tr("Invalid light type or mode");
    instance.translator_map_["Invalid light mode"] = tr("Invalid light mode");
    instance.translator_map_["Light values must be finite"] = tr("Light values must be finite");
    instance.translator_map_["Light count must be between 1 and the shader limit"] =
        tr("Light count must be between 1 and the shader limit");
    instance.translator_map_["Light direction must be nonzero"] = tr("Light direction must be nonzero");
    instance.translator_map_["Point light position or attenuation is invalid"] =
        tr("Point light position or attenuation is invalid");
    instance.translator_map_["Spot light values must be finite and attenuation must be valid"] =
        tr("Spot light values must be finite and attenuation must be valid");
    instance.translator_map_["Direction must be nonzero and 0 <= inner < outer < 90 degrees"] =
        tr("Direction must be nonzero and 0 <= inner < outer < 90 degrees");
    instance.translator_map_["light"] = tr("light");
    return instance;
}
QString Translator::Tr(const QString &value)
{
    return translator_map_[value];
}
