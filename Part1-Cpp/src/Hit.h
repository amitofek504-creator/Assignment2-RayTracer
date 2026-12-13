#pragma once

#include <glm/glm.hpp>

namespace rt {

class Object; // מספיק להצהיר, כי שומרים רק מצביע

// הפגיעה הקרובה ביותר של קרן
struct Hit {
    float t = 0.0f;
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f};         // באורך 1, פונה אל הקרן
    const Object* object = nullptr; // באיזה עצם פגענו
};

} // namespace rt
