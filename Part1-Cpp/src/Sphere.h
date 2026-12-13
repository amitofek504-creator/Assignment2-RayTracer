#pragma once

#include "Object.h"

namespace rt {

class Sphere : public Object {
public:
    Sphere(const glm::vec3& center, float radius, const Material& material)
        : Object(material), center(center), radius(radius) {}

    bool intersect(const Ray& ray, float& t) const override;

    // מהמרכז החוצה. החלוקה ברדיוס נותנת אורך 1.
    glm::vec3 normalAt(const glm::vec3& point) const override { return (point - center) / radius; }

    // איפה קרן שמתחילה בתוך הכדור יוצאת ממנו (לזכוכית)
    float farRoot(const Ray& ray) const;

    glm::vec3 center;
    float radius;

private:
    // המשוואה הריבועית. false אם אין פגיעה.
    bool solve(const Ray& ray, float& t1, float& t2) const;
};

} // namespace rt
