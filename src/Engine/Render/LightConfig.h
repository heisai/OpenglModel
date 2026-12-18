#pragma once

#include <glm/glm.hpp>
#include <variant>
#include <vector>

namespace Lighting {

enum class LightType { Directional, Point, Spot };
enum class LightMode { Single, Multiple };

namespace Defaults {
inline const glm::vec3 kPrimaryPosition{1.2f, 1.0f, 2.0f};
inline const glm::vec3 kPrimaryDirection{-1.2f, -1.0f, -2.0f};
inline const glm::vec3 kSpotPosition{1.2f, 2.0f, 2.0f};
inline const glm::vec3 kSpotDirection{-1.2f, -2.0f, -2.0f};
inline constexpr float kInnerAngleDegrees = 20.0f;
inline constexpr float kOuterAngleDegrees = 30.0f;
}

struct Attenuation {
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
};

struct DirectionalLight {
    glm::vec3 direction{Defaults::kPrimaryDirection};
    static constexpr LightType type = LightType::Directional;
};

struct PointLight {
    glm::vec3 position{Defaults::kPrimaryPosition};
    static constexpr LightType type = LightType::Point;
    Attenuation attenuation;
};

struct SpotLight {
    static constexpr LightType type = LightType::Spot;
    glm::vec3 position{Defaults::kSpotPosition};
    glm::vec3 direction{Defaults::kSpotDirection};
    Attenuation attenuation;
    float innerAngleDegrees = Defaults::kInnerAngleDegrees;
    float outerAngleDegrees = Defaults::kOuterAngleDegrees;
};
using LightParameters = std::variant<DirectionalLight, PointLight, SpotLight>;
inline LightType typeOf(const LightParameters& parameters)
{
    return std::visit([](const auto& light) {
        return std::remove_cvref_t<decltype(light)>::type;
    }, parameters);
}
struct Light {
    bool enabled = true;
    glm::vec3 ambient{0.2f};
    glm::vec3 diffuse{0.5f};
    glm::vec3 specular{1.0f};
    std::variant<DirectionalLight, PointLight, SpotLight> parameters = DirectionalLight{};
};

struct LightState {
    static constexpr int kMaxLights = 8;

    LightMode mode = LightMode::Single;
    std::vector<Light> lights{
        Light{},
        Light{true, glm::vec3(0.05f), glm::vec3(0.35f), glm::vec3(0.5f),
              PointLight{glm::vec3(-2.0f, 2.0f, 1.0f)}},
        Light{true, glm::vec3(0.02f), glm::vec3(0.3f), glm::vec3(0.4f), SpotLight{}}
    };
};

} // namespace Lighting
