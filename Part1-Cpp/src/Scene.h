#pragma once

#include "Light.h"
#include "Object.h"
#include "Plane.h"
#include "RayCamera.h"
#include "Sphere.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

namespace rt {

// כל מה שנקרא מקובץ הסצנה.
// מצביעים לאב, כדי שכדורים ומישורים יהיו באותה רשימה.
struct Scene {
    RayCamera camera;
    glm::vec3 ambient{0.0f}; // השורה a
    std::vector<std::unique_ptr<Object>> objects;
    std::vector<std::unique_ptr<Light>> lights;

    float checkerScale = 0.5f; // גודל משבצת. משנים רק בבונוס.
};

} // namespace rt
