#pragma once

#include "Object.h"

namespace rt {

// מישור ax + by + cz + d = 0, נשמר עם נורמל באורך 1
class Plane : public Object {
public:
    // ארבעת המספרים מהקובץ, כמו שהם
    Plane(const glm::vec4& coefficients, const Material& material);

    bool intersect(const Ray& ray, float& t) const override;

    // אותו נורמל בכל נקודה
    glm::vec3 normalAt(const glm::vec3& /*point*/) const override { return normal; }

    glm::vec3 normal;
    float offset; // ה-d אחרי הנרמול
};

} // namespace rt
