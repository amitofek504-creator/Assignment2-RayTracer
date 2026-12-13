#pragma once

#include <glm/glm.hpp>

namespace rt {

// מרחק קטן: קרן חדשה מתחילה קצת מעל המשטח, כדי לא לפגוע בו שוב
constexpr float EPSILON = 1e-4f;

// קרן: כל נקודה עליה היא origin + t * direction
struct Ray {
    glm::vec3 origin;
    glm::vec3 direction; // באורך 1, ולכן t הוא המרחק

    Ray(const glm::vec3& origin, const glm::vec3& direction)
        : origin(origin), direction(glm::normalize(direction)) {}

    glm::vec3 at(float t) const { return origin + t * direction; }
};

} // namespace rt
