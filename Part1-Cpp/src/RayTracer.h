#pragma once

#include "Ray.h"
#include "Scene.h"

#include <glm/glm.hpp>

#include <vector>

namespace rt {

// כמה קרניים לכל היותר לפיקסל (מראות וזכוכית)
constexpr int MAX_DEPTH = 5;

// מקדם השבירה של זכוכית (באוויר: 1)
constexpr float GLASS_INDEX = 1.5f;

// הצבע שהקרן רואה. depth הוא 0 לקרן מהעין.
glm::vec3 traceRay(const Scene& scene, const Ray& ray, int depth);

// כל התמונה: 3 בתים לפיקסל, השורה העליונה ראשונה
std::vector<unsigned char> renderImage(const Scene& scene, int width, int height);

} // namespace rt
