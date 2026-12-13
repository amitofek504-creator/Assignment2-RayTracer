#include "Sphere.h"

#include <cmath>

namespace rt {

// מציבים את הקרן במשוואת הכדור: a*t^2 + b*t + c = 0.
// ב-double ועם a אמיתי (לא 1): כשהעין רחוקה, כמו ב-scene21, float לא מדויק מספיק.
bool Sphere::solve(const Ray& ray, float& t1, float& t2) const {
    glm::dvec3 oc = glm::dvec3(ray.origin) - glm::dvec3(center);
    glm::dvec3 direction = glm::dvec3(ray.direction);
    double a = glm::dot(direction, direction);
    double b = 2.0 * glm::dot(direction, oc);
    double c = glm::dot(oc, oc) - double(radius) * double(radius);

    double discriminant = b * b - 4.0 * a * c;
    if (discriminant < 0.0) {
        return false; // הקרן מפספסת
    }

    double root = std::sqrt(discriminant);
    t1 = float((-b - root) / (2.0 * a)); // כניסה
    t2 = float((-b + root) / (2.0 * a)); // יציאה
    return true;
}

bool Sphere::intersect(const Ray& ray, float& t) const {
    float t1, t2;
    if (!solve(ray, t1, t2)) {
        return false;
    }
    if (t1 > EPSILON) { // הכדור לפנינו
        t = t1;
        return true;
    }
    if (t2 > EPSILON) { // אנחנו בתוך הכדור
        t = t2;
        return true;
    }
    return false; // הכדור מאחורינו
}

// מבפנים לוקחים את השורש הרחוק: הקרוב יכול לצאת קטנטן מטעות עיגול
float Sphere::farRoot(const Ray& ray) const {
    float t1, t2;
    if (!solve(ray, t1, t2)) {
        return 0.0f;
    }
    return t2;
}

} // namespace rt
