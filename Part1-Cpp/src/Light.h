#pragma once

#include <glm/glm.hpp>

#include <limits>

namespace rt {

// מחלקת האב של האורות: כל אור עונה על שלוש שאלות
class Light {
public:
    explicit Light(const glm::vec3& intensity) : intensity(intensity) {}
    virtual ~Light() = default;

    // הכיוון מהנקודה אל האור (L), באורך 1
    virtual glm::vec3 directionFrom(const glm::vec3& point) const = 0;

    // המרחק לאור. קרן צל בודקת חסימות רק עד שם.
    virtual float distanceFrom(const glm::vec3& point) const = 0;

    // האם האור מגיע לנקודה (בספוט: בתוך החרוט)
    virtual bool illuminates(const glm::vec3& point) const = 0;

    glm::vec3 intensity;
};

// אור כיווני, כמו השמש
class DirectionalLight : public Light {
public:
    DirectionalLight(const glm::vec3& direction, const glm::vec3& intensity)
        : Light(intensity), direction(glm::normalize(direction)) {}

    // הפוך לכיוון שהאור נע בו
    glm::vec3 directionFrom(const glm::vec3& /*point*/) const override { return -direction; }

    // האור באינסוף: כל עצם בדרך חוסם
    float distanceFrom(const glm::vec3& /*point*/) const override {
        return std::numeric_limits<float>::infinity();
    }

    bool illuminates(const glm::vec3& /*point*/) const override { return true; }

    glm::vec3 direction; // לאן האור נע
};

// ספוט: מנורה במקום מסוים, שמאירה רק בתוך חרוט
class SpotLight : public Light {
public:
    SpotLight(const glm::vec3& position, const glm::vec3& direction, float cosCutoff,
              const glm::vec3& intensity)
        : Light(intensity), position(position), direction(glm::normalize(direction)),
          cosCutoff(cosCutoff) {}

    glm::vec3 directionFrom(const glm::vec3& point) const override {
        return glm::normalize(position - point);
    }

    // עצם שמאחורי המנורה לא חוסם
    float distanceFrom(const glm::vec3& point) const override {
        return glm::length(position - point);
    }

    // זווית קטנה = קוסינוס גדול, אז משווים קוסינוסים ולא זוויות
    bool illuminates(const glm::vec3& point) const override {
        return glm::dot(glm::normalize(point - position), direction) >= cosCutoff;
    }

    glm::vec3 position;
    glm::vec3 direction; // לאן הספוט מכוון
    float cosCutoff;     // מהשורה p: קוסינוס, לא זווית
};

} // namespace rt
