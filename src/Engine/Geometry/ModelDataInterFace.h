#ifndef MODELDATAINTERFACE_H
#define MODELDATAINTERFACE_H
#include <iostream>
#include <vector>
#include <memory>
#include <cstddef>
#include <cstdint>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <glm/glm.hpp>
#include <QString>
#include "../../Common/Translator.h"
inline void InitLogging()
{
	try {
		auto logger = spdlog::stdout_color_mt("OpenGlEngine");
		// 初始化控制台日志器，并设置默认格式、级别和刷新策略。
		logger->set_pattern("[%^%l%$] [%s:%# %!] %v");
		spdlog::set_default_logger(logger);
		spdlog::set_level(spdlog::level::info);
		spdlog::flush_on(spdlog::level::info);
		// 可选的详细日志格式，包含时间和源码位置等信息。
		//logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%^%l%$] [%s:%# %!] %v");
		// 如需在 Windows 控制台中启用 UTF-8，可取消注释以下设置。
		//SetConsoleOutputCP(CP_UTF8);
		//SetConsoleCP(CP_UTF8);
	}
	catch (...) {
		// 日志初始化失败时不阻断程序启动。
	}
}
// 为 fmt/spdlog 提供 glm::vec3 的格式化支持。
template <>
struct fmt::formatter<glm::vec3> {
	constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }

	template <typename FormatContext>
	auto format(const glm::vec3& v, FormatContext& ctx) {
		// 按 (x, y, z) 输出，分量保留三位小数。
		return fmt::format_to(ctx.out(), "({:.3f}, {:.3f}, {:.3f})", v.x, v.y, v.z);
	}
};
// 统一封装 spdlog 的信息、警告和错误级别日志宏。
#define LogInfo(...)  SPDLOG_INFO(__VA_ARGS__)
#define LogWarn(...)  SPDLOG_WARN(__VA_ARGS__)
#define LogError(...) SPDLOG_ERROR(__VA_ARGS__)
// 模型创建、渲染效果及清理操作的标识。
enum class OperatorAction
{
	// 屏幕渲染对象。
	ScreenRender = 0,
	// 模型类型标识。
	CreatCyliner ,// 圆柱
	CreatCube,// 立方体
	CreatTourse,// 圆环
	CreatGrid,	// 网格地面
	CreatAxis,// 坐标轴
	CreatPlanet,// 行星
	CreatLight,// 光源
	// 渲染效果标识。
	RenderInversion,   // 反色
	RenderGrayscale,   // 灰度
	RenderSharpen,   // 锐化
	RenderBlur,   // 模糊
	RenderDetection,   // 边缘检测
	RenderSky,	// 天空渲染
	RenderBlasting,	// 爆炸效果
	RenderShadow, // 阴影
	// 清理或关闭效果的操作标识。
	ClearSkyBox,// 清除天空盒
	ClearCreatModel,// 清除创建的模型
	ClearBlasting,	// 清除爆炸效果
	ClearRender	// 关闭后处理
};
// GPU 绘制时使用的基本图元类型。
enum class PrimitiveTopology {
	Triangles, // 三角形
	Lines, // 线段
	Points // 点
};
// 单个顶点的位置、法线、纹理坐标和颜色。
struct Vertex
{
	glm::vec3 position{};	// 顶点位置
	glm::vec3 normal{};		// 法线方向
	glm::vec2 texCoord{};	// 纹理坐标
	glm::vec4 color{ 1.0f, 1.0f, 1.0f, 1.0f };	// 顶点颜色，默认白色
};

// 一个模型的顶点数据、索引数据及绘制方式。
struct MeshData
{
	PrimitiveTopology topology = PrimitiveTopology::Triangles;// 图元类型，默认按三角形绘制
	std::vector<Vertex> vertices;	// 顶点数组
	std::vector<uint32_t> indices;	// 顶点索引；为空时可使用非索引绘制
	std::string model_name_; // 模型显示名称
};


// 为不同模型数据生成器提供统一的获取接口。
class ModelDataInterFace{
public:
    virtual ~ModelDataInterFace() = default;
	// 生成并返回该模型的网格数据。
    virtual MeshData GetModelDatas() = 0;
};

#endif // MODELDATAINTERFACE_H
