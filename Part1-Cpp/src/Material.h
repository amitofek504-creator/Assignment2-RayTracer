#pragma once

#include <glm/glm.hpp>

namespace rt {

// לפי האות בקובץ: o רגיל, r מראה, t שקוף
enum class MaterialType { Normal, Reflective, Transparent };

// מקדם הברק, זהה לכל העצמים
constexpr float SPECULAR_COEFFICIENT = 0.7f;

struct Material {
    glm::vec3 color{0.0f};  // משמש גם לאמביינט וגם לדיפיוז
    float shininess = 1.0f; // החזקה n של הברק
    MaterialType type = MaterialType::Normal;
};

} // namespace rt
