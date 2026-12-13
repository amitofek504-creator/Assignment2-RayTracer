#include "SceneParser.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace rt {

static MaterialType typeFromLetter(char letter) {
    if (letter == 'r') return MaterialType::Reflective;
    if (letter == 't') return MaterialType::Transparent;
    return MaterialType::Normal;
}

bool loadScene(const std::string& path, Scene& scene) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Cannot open scene file: " << path << "\n";
        return false;
    }

    // אוספים לפי אות ומחברים בסוף, כך שהסדר בקובץ לא משנה
    std::vector<char> objectLetters;     // o / r / t
    std::vector<glm::vec4> objectValues; // כדור או מישור
    std::vector<glm::vec4> colors;       // c
    std::vector<glm::vec4> directions;   // d
    std::vector<glm::vec4> positions;    // p
    std::vector<glm::vec4> intensities;  // i

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line);
        char letter;
        glm::vec4 v;
        // >> מדלג על רווחים, גם בסוף השורה
        if (!(words >> letter >> v.x >> v.y >> v.z >> v.w)) {
            continue; // שורה ריקה או לא תקינה
        }

        switch (letter) {
            case 'e':
                scene.camera.eye = glm::vec3(v);
                scene.camera.screenDistance = v.w;
                break;
            case 'u':
                scene.camera.up = glm::vec3(v);
                scene.camera.screenHeight = v.w;
                break;
            case 'f':
                scene.camera.forward = glm::vec3(v);
                scene.camera.screenWidth = v.w;
                break;
            case 'a':
                scene.ambient = glm::vec3(v);
                break;
            case 'o':
            case 'r':
            case 't':
                objectLetters.push_back(letter);
                objectValues.push_back(v);
                break;
            case 'c': colors.push_back(v); break;
            case 'd': directions.push_back(v); break;
            case 'p': positions.push_back(v); break;
            case 'i': intensities.push_back(v); break;
            default:
                std::cerr << "Unknown line in scene file: " << line << "\n";
        }
    }

    // הצבע ה-k שייך לעצם ה-k, כולל מראות ושקופים
    if (colors.size() < objectValues.size()) {
        std::cerr << "Every object needs a 'c' line\n";
        return false;
    }
    for (size_t k = 0; k < objectValues.size(); k++) {
        Material material;
        material.color = glm::vec3(colors[k]);
        material.shininess = colors[k].w;
        material.type = typeFromLetter(objectLetters[k]);

        glm::vec4 v = objectValues[k];
        if (v.w > 0.0f) { // רדיוס חיובי: כדור
            scene.objects.push_back(std::make_unique<Sphere>(glm::vec3(v), v.w, material));
        } else {          // אחרת: מישור
            scene.objects.push_back(std::make_unique<Plane>(v, material));
        }
    }

    // העוצמה ה-k לכיוון ה-k, והמיקום ה-k לספוט ה-k
    if (intensities.size() < directions.size()) {
        std::cerr << "Every light needs an 'i' line\n";
        return false;
    }
    size_t spotCount = 0;
    for (size_t k = 0; k < directions.size(); k++) {
        glm::vec3 direction(directions[k]);
        glm::vec3 intensity(intensities[k]);

        bool isSpot = directions[k].w > 0.5f; // 1 ספוט, 0 אור כיווני
        if (isSpot) {
            if (spotCount >= positions.size()) {
                std::cerr << "Every spotlight needs a 'p' line\n";
                return false;
            }
            glm::vec4 p = positions[spotCount];
            spotCount++;
            scene.lights.push_back(std::make_unique<SpotLight>(glm::vec3(p), direction, p.w, intensity));
        } else {
            scene.lights.push_back(std::make_unique<DirectionalLight>(direction, intensity));
        }
    }
    return true;
}

static std::ostream& operator<<(std::ostream& out, const glm::vec3& v) {
    return out << "(" << v.x << ", " << v.y << ", " << v.z << ")";
}

static const char* typeName(MaterialType type) {
    if (type == MaterialType::Reflective) return "reflective";
    if (type == MaterialType::Transparent) return "transparent";
    return "normal";
}

void printScene(const Scene& scene) {
    const RayCamera& cam = scene.camera;
    std::cout << "eye " << cam.eye << " distance " << cam.screenDistance << "\n"
              << "up " << cam.up << " height " << cam.screenHeight << "\n"
              << "forward " << cam.forward << " width " << cam.screenWidth << "\n"
              << "ambient " << scene.ambient << "\n";

    for (const auto& object : scene.objects) {
        const Material& m = object->material;
        // בודק בזמן ריצה אם העצם הוא כדור או מישור
        if (const auto* sphere = dynamic_cast<const Sphere*>(object.get())) {
            std::cout << "sphere centre " << sphere->center << " radius " << sphere->radius;
        } else if (const auto* plane = dynamic_cast<const Plane*>(object.get())) {
            std::cout << "plane normal " << plane->normal << " offset " << plane->offset;
        }
        std::cout << ", " << typeName(m.type) << ", colour " << m.color
                  << ", shininess " << m.shininess << "\n";
    }

    for (const auto& light : scene.lights) {
        if (const auto* spot = dynamic_cast<const SpotLight*>(light.get())) {
            std::cout << "spotlight at " << spot->position << " direction " << spot->direction
                      << " cos(cutoff) " << spot->cosCutoff;
        } else if (const auto* sun = dynamic_cast<const DirectionalLight*>(light.get())) {
            std::cout << "directional light direction " << sun->direction;
        }
        std::cout << ", intensity " << light->intensity << "\n";
    }
}

} // namespace rt
