#pragma once

#include "Material.h"
#include "Ray.h"

#include <glm/glm.hpp>

namespace rt {

// מחלקת האב של הצורות. כל צורה מממשת את שתי הפונקציות בעצמה.
class Object {
public:
    explicit Object(const Material& material) : material(material) {}

    virtual ~Object() = default; // וירטואלי, כי מוחקים דרך מצביע לאב

    // אם יש פגיעה רחוקה מ-EPSILON: t מקבל את הקרובה, ומחזירים true
    virtual bool intersect(const Ray& ray, float& t) const = 0;

    // הנורמל בנקודה, באורך 1
    virtual glm::vec3 normalAt(const glm::vec3& point) const = 0;

    Material material;
};

} // namespace rt
