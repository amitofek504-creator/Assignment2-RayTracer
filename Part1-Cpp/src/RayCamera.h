#pragma once

#include "Ray.h"

#include <glm/glm.hpp>

namespace rt {

// המצלמה מהשורות e, u, f. השם Camera כבר תפוס במנוע.
struct RayCamera {
    glm::vec3 eye{0.0f, 0.0f, 4.0f};      // e
    glm::vec3 up{0.0f, 1.0f, 0.0f};       // u
    glm::vec3 forward{0.0f, 0.0f, -1.0f}; // f, אל המסך
    float screenDistance = 4.0f;          // הערך הרביעי של e
    float screenHeight = 2.0f;            // הערך הרביעי של u
    float screenWidth = 2.0f;             // הערך הרביעי של f

    // הקרן דרך מרכז הפיקסל. שורה 0 היא העליונה.
    Ray rayThroughPixel(int row, int col, int imageWidth, int imageHeight) const;
};

} // namespace rt
