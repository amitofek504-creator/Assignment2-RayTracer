#include "Plane.h"

#include <cmath>

namespace rt {

// מחלקים הכול באורך של (a,b,c): אותו מישור, עם נורמל באורך 1
Plane::Plane(const glm::vec4& coefficients, const Material& material)
    : Object(material) {
    glm::vec3 abc(coefficients);
    float length = glm::length(abc);
    normal = abc / length;
    offset = coefficients.w / length;
}

// מציבים את הקרן: N.(O + t*D) + offset = 0
bool Plane::intersect(const Ray& ray, float& t) const {
    float denominator = glm::dot(normal, ray.direction);
    if (std::abs(denominator) < 1e-6f) {
        return false; // הקרן מקבילה למישור
    }
    t = -(glm::dot(normal, ray.origin) + offset) / denominator;
    return t > EPSILON; // רק אם המישור לפנינו
}

} // namespace rt
