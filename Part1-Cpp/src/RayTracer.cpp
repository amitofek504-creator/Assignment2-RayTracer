#include "RayTracer.h"

#include "Hit.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rt {

// העצם הקרוב ביותר שהקרן פוגעת בו. false אם אין.
static bool findNearestHit(const Scene& scene, const Ray& ray, Hit& hit) {
    float nearest = std::numeric_limits<float>::infinity();
    const Object* nearestObject = nullptr;

    for (const auto& object : scene.objects) {
        float t;
        if (object->intersect(ray, t) && t < nearest) {
            nearest = t;
            nearestObject = object.get();
        }
    }
    if (nearestObject == nullptr) {
        return false;
    }

    hit.t = nearest;
    hit.point = ray.at(nearest);
    hit.object = nearestObject;
    hit.normal = nearestObject->normalAt(hit.point);
    // הנורמל צריך לפנות אל הקרן
    if (glm::dot(hit.normal, ray.direction) > 0.0f) {
        hit.normal = -hit.normal;
    }
    return true;
}

// האם עצם מסתיר את האור מהנקודה?
static bool isInShadow(const Scene& scene, const Hit& hit, const Light& light) {
    // מתחילים קצת מעל המשטח, כדי לא לפגוע בו עצמו
    Ray shadowRay(hit.point + EPSILON * hit.normal, light.directionFrom(hit.point));
    float distanceToLight = light.distanceFrom(hit.point);

    for (const auto& object : scene.objects) {
        float t;
        if (object->intersect(shadowRay, t) && t < distanceToLight) { // רק עצם לפני האור
            return true;
        }
    }
    return false;
}

// הפונקציה מההוראות. משבצת כהה מחזירה חצי מהצבע.
static glm::vec3 checkerboardColor(glm::vec3 rgbColor, glm::vec3 hitPoint, float scaleParameter) {
    float checkerboard = 0;
    if (hitPoint.x < 0) {
        checkerboard += std::floor((0.5f - hitPoint.x) / scaleParameter);
    } else {
        checkerboard += std::floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.y < 0) {
        checkerboard += std::floor((0.5f - hitPoint.y) / scaleParameter);
    } else {
        checkerboard += std::floor(hitPoint.y / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5f) - int(checkerboard * 0.5f);
    checkerboard *= 2;
    if (checkerboard > 0.5f) {
        return 0.5f * rgbColor;
    }
    return rgbColor;
}

// Phong: אמביינט, ולכל אור דיפיוז וברק
static glm::vec3 phongColor(const Scene& scene, const Ray& ray, const Hit& hit) {
    const Material& material = hit.object->material;
    glm::vec3 N = hit.normal;
    glm::vec3 V = -ray.direction; // אל העין

    // הצבע משמש לאמביינט ולדיפיוז. במישור, משבצת כהה מחצה את שניהם, כמו בתמונות הדוגמה.
    glm::vec3 objectColor = material.color;
    if (dynamic_cast<const Plane*>(hit.object) != nullptr) {
        objectColor = checkerboardColor(material.color, hit.point, scene.checkerScale);
    }

    glm::vec3 color = objectColor * scene.ambient; // כפל רכיב ברכיב

    for (const auto& light : scene.lights) {
        if (!light->illuminates(hit.point)) continue; // מחוץ לחרוט
        if (isInShadow(scene, hit, *light)) continue;  // בצל

        glm::vec3 L = light->directionFrom(hit.point);
        float diffuse = glm::dot(N, L);
        if (diffuse <= 0.0f) continue; // האור מאחורי המשטח

        glm::vec3 R = glm::reflect(-L, N); // האור אחרי ההחזרה מהמשטח
        float specular = std::pow(std::max(0.0f, glm::dot(V, R)), material.shininess);

        color += (objectColor * diffuse + SPECULAR_COEFFICIENT * specular) * light->intensity;
    }
    return color;
}

// מראה: הצבע הוא מה שהקרן המוחזרת רואה
static glm::vec3 reflectedColor(const Scene& scene, const Ray& ray, const Hit& hit, int depth) {
    glm::vec3 reflected = glm::reflect(ray.direction, hit.normal); // D - 2(D.N)N
    Ray reflectedRay(hit.point + EPSILON * hit.normal, reflected);
    return traceRay(scene, reflectedRay, depth + 1);
}

// זכוכית: נשברת פנימה, יוצאת בצד השני, נשברת שוב וממשיכה
static glm::vec3 refractedColor(const Scene& scene, const Ray& ray, const Hit& hit, int depth) {
    const Sphere* sphere = dynamic_cast<const Sphere*>(hit.object);
    if (sphere == nullptr) {
        return phongColor(scene, ray, hit); // רק כדור יכול להיות שקוף
    }

    // כניסה מאוויר לזכוכית
    glm::vec3 insideDirection = glm::refract(ray.direction, hit.normal, 1.0f / GLASS_INDEX);
    Ray insideRay(hit.point - EPSILON * hit.normal, insideDirection); // קצת בפנים

    // נקודת היציאה: השורש הרחוק
    float tExit = sphere->farRoot(insideRay);
    glm::vec3 exitPoint = insideRay.at(tExit);
    glm::vec3 outward = sphere->normalAt(exitPoint);

    // יציאה מזכוכית לאוויר, עם הנורמל הפנימי
    glm::vec3 outsideDirection = glm::refract(insideRay.direction, -outward, GLASS_INDEX);

    // וקטור אפס = החזרה פנימית מלאה. בכדור זה לא קורה, אבל ליתר ביטחון.
    if (glm::length(outsideDirection) < 1e-6f) {
        Ray bounceInside(exitPoint - EPSILON * outward, glm::reflect(insideRay.direction, -outward));
        return traceRay(scene, bounceInside, depth + 1);
    }

    // העומק עולה רק אחרי היציאה, כמו בהוראות
    Ray outsideRay(exitPoint + EPSILON * outward, outsideDirection);
    return traceRay(scene, outsideRay, depth + 1);
}

glm::vec3 traceRay(const Scene& scene, const Ray& ray, int depth) {
    // הקרן מהעין היא 0, אז לכל היותר 5 קרניים, כמו בתמונות הדוגמה
    if (depth >= MAX_DEPTH) {
        return glm::vec3(0.0f);
    }

    Hit hit;
    if (!findNearestHit(scene, ray, hit)) {
        return glm::vec3(0.0f); // רקע שחור
    }

    MaterialType type = hit.object->material.type;
    if (type == MaterialType::Reflective) {
        return reflectedColor(scene, ray, hit, depth);
    }
    if (type == MaterialType::Transparent) {
        return refractedColor(scene, ray, hit, depth);
    }
    return phongColor(scene, ray, hit);
}

std::vector<unsigned char> renderImage(const Scene& scene, int width, int height) {
    std::vector<unsigned char> pixels(width * height * 3);

    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            Ray ray = scene.camera.rayThroughPixel(row, col, width, height);
            glm::vec3 color = traceRay(scene, ray, 0);

            color = glm::clamp(color, 0.0f, 1.0f); // אחרת ערך מעל 1 "מתגלגל" בבית

            int index = (row * width + col) * 3;
            pixels[index + 0] = static_cast<unsigned char>(color.r * 255.0f + 0.5f);
            pixels[index + 1] = static_cast<unsigned char>(color.g * 255.0f + 0.5f);
            pixels[index + 2] = static_cast<unsigned char>(color.b * 255.0f + 0.5f);
        }
    }
    return pixels;
}

} // namespace rt
