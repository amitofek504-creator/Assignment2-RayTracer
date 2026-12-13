#pragma once

#include "Scene.h"

#include <string>

namespace rt {

// קורא את הקובץ. false אם הוא לא נפתח או שחסרות שורות.
bool loadScene(const std::string& path, Scene& scene);

// מדפיס את מה שנקרא, לבדיקה
void printScene(const Scene& scene);

} // namespace rt
