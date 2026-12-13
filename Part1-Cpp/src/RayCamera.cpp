#include "RayCamera.h"

namespace rt {

// מצלמה חופשית (שלב 2). שלב 1 הוא מקרה פרטי שלה.
Ray RayCamera::rayThroughPixel(int row, int col, int imageWidth, int imageHeight) const {
    // שלושה כיוונים ניצבים באורך 1
    glm::vec3 towardScreen = glm::normalize(forward);
    glm::vec3 right = glm::normalize(glm::cross(towardScreen, up));
    glm::vec3 screenUp = glm::cross(right, towardScreen); // מחדש, כי u לא חייב להיות ניצב

    glm::vec3 screenCenter = eye + screenDistance * towardScreen;

    // מרכז הפיקסל, בין -0.5 ל-0.5. ב-y הפוך, כי שורה 0 למעלה.
    float x = (col + 0.5f) / imageWidth - 0.5f;
    float y = 0.5f - (row + 0.5f) / imageHeight;

    glm::vec3 pixelCenter = screenCenter + (x * screenWidth) * right + (y * screenHeight) * screenUp;
    return Ray(eye, pixelCenter - eye);
}

} // namespace rt
