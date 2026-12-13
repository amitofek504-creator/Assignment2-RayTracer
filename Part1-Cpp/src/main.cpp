// קורא סצנה ושומר אותה כ-PNG. מריצים מתוך bin:
//   main.exe <scene.txt> [out.png] [--size N] [--checker S] [--print]
// size ו-checker משמשים בבונוס, print מדפיס את הסצנה שנקראה.
#include "RayTracer.h"
#include "SceneParser.h"

#include <stb/stb_image_write.h>

#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "usage: main.exe <scene.txt> [out.png] [--size N] [--checker S] [--print]\n";
        return 1;
    }

    std::string scenePath = argv[1];
    std::string outPath;
    int size = 1000;
    float checkerScale = 0.5f;
    bool print = false;

    // שאר הארגומנטים, בכל סדר
    for (int k = 2; k < argc; k++) {
        std::string arg = argv[k];
        if (arg == "--size" && k + 1 < argc) {
            size = std::stoi(argv[++k]);
        } else if (arg == "--checker" && k + 1 < argc) {
            checkerScale = std::stof(argv[++k]);
        } else if (arg == "--print") {
            print = true;
        } else {
            outPath = arg;
        }
    }

    // ברירת מחדל: out/<שם הסצנה>.png
    if (outPath.empty()) {
        std::string name = std::filesystem::path(scenePath).stem().string();
        outPath = "out/" + name + ".png";
    }
    std::filesystem::path outFolder = std::filesystem::path(outPath).parent_path();
    if (!outFolder.empty()) {
        std::filesystem::create_directories(outFolder);
    }

    rt::Scene scene;
    if (!rt::loadScene(scenePath, scene)) {
        return 1;
    }
    scene.checkerScale = checkerScale;
    if (print) {
        rt::printScene(scene);
    }

    std::vector<unsigned char> pixels = rt::renderImage(scene, size, size);

    // 3 ערוצים, כל שורה size * 3 בתים
    if (!stbi_write_png(outPath.c_str(), size, size, 3, pixels.data(), size * 3)) {
        std::cerr << "Cannot write " << outPath << "\n";
        return 1;
    }
    std::cout << "Saved " << outPath << "\n";
    return 0;
}
