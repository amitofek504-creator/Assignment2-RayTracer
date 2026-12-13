// בונוס FFT: ספקטרום, שחזור מתמונה קטנה, והשוואה. אופן השימוש מודפס בסוף main.
// לא בתיקייה src, כי ה-Makefile מקמפל שם הכול ויהיו שתי פונקציות main.
#include <fftw3/fftw3.h>
#include <stb/stb_image.h>
#include <stb/stb_image_write.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// תמונה באפור, כל פיקסל בין 0 ל-1
struct GrayImage {
    int width = 0;
    int height = 0;
    std::vector<double> pixels; // שורה אחרי שורה
};

// טוען PNG, וכל פיקסל הופך לממוצע של שלושת הצבעים
static bool loadGray(const char* path, GrayImage& image) {
    int channels;
    unsigned char* data = stbi_load(path, &image.width, &image.height, &channels, 3);
    if (data == nullptr) {
        std::printf("Cannot read %s\n", path);
        return false;
    }
    image.pixels.resize(image.width * image.height);
    for (int k = 0; k < image.width * image.height; k++) {
        image.pixels[k] = (data[3 * k] + data[3 * k + 1] + data[3 * k + 2]) / (3.0 * 255.0);
    }
    stbi_image_free(data);
    return true;
}

static bool saveGray(const char* path, const GrayImage& image) {
    std::vector<unsigned char> bytes(image.width * image.height);
    for (int k = 0; k < image.width * image.height; k++) {
        double value = std::clamp(image.pixels[k], 0.0, 1.0);
        bytes[k] = static_cast<unsigned char>(value * 255.0 + 0.5);
    }
    return stbi_write_png(path, image.width, image.height, 1, bytes.data(), image.width) != 0;
}

// FFT דו-ממדי. חצי מהעמודות חסר, כי בתמונה ממשית (-x,-y) הוא הצמוד של (x,y).
// complex ו-fftw_complex בנויים אותו דבר בזיכרון, לכן מותר להמיר.
static std::vector<std::complex<double>> forwardFFT(const GrayImage& image) {
    int columns = image.width / 2 + 1;
    std::vector<double> input = image.pixels;
    std::vector<std::complex<double>> spectrum(image.height * columns);

    fftw_plan plan = fftw_plan_dft_r2c_2d(image.height, image.width, input.data(),
                                          reinterpret_cast<fftw_complex*>(spectrum.data()),
                                          FFTW_ESTIMATE);
    fftw_execute(plan);
    fftw_destroy_plan(plan);
    return spectrum;
}

// אינדקס -> תדר עם סימן: אחרי האמצע באים השליליים (n-1 הוא -1)
static int signedFrequency(int index, int size) {
    return (index <= size / 2) ? index : index - size;
}

// spectrum: שלבים 2, 3 ו-5 בהוראות

struct Peak {
    double amplitude;
    int fx;
    int fy;
};

// בשביל std::sort: החזק קודם
static bool strongerFirst(const Peak& a, const Peak& b) {
    return a.amplitude > b.amplitude;
}

static int runSpectrum(const char* inPath, const char* outPath, double threshold) {
    GrayImage image;
    if (!loadGray(inPath, image)) return 1;
    int width = image.width;
    int height = image.height;
    int columns = width / 2 + 1;
    std::vector<std::complex<double>> spectrum = forwardFFT(image);

    // מחלקים במספר הפיקסלים, כך שגל בעוצמה A נותן A/2 בכל גודל תמונה
    double pixelCount = double(width) * height;

    // 1. התדר הכי חזק, בלי (0,0) שהוא רק הבהירות הממוצעת
    std::vector<Peak> peaks;
    double strongest = 0.0;
    for (int ky = 0; ky < height; ky++) {
        for (int kx = 0; kx < columns; kx++) {
            if (kx == 0 && ky == 0) continue;
            double amplitude = std::abs(spectrum[ky * columns + kx]) / pixelCount;
            strongest = std::max(strongest, amplitude);
            peaks.push_back({amplitude, kx, signedFrequency(ky, height)});
        }
    }

    // 2. התדר הגבוה ביותר שעוד מעל הסף. לשחמט יש אינסוף הרמוניות שנחלשות כמו 1/k,
    // אז אין לו תדר מקסימלי אמיתי, והסף הוא ההחלטה שלנו.
    int maxFrequency = 0;
    for (const Peak& peak : peaks) {
        if (peak.amplitude >= threshold * strongest) {
            maxFrequency = std::max(maxFrequency, std::max(peak.fx, std::abs(peak.fy)));
        }
    }

    // 3. נייקוויסט: יותר מ-2 דגימות לכל מחזור, לכן N = 2*fmax + 1
    int samples = 2 * maxFrequency + 1;

    std::printf("image %dx%d\n", width, height);
    std::printf("strongest frequency amplitude %.4f\n", strongest);
    std::printf("threshold %.0f%% -> highest frequency %d cycles per image\n", threshold * 100, maxFrequency);
    std::printf("Nyquist: N = 2*%d + 1 = %d samples per side -> %d rays (now %d)\n",
                maxFrequency, samples, samples * samples, width * height);

    // הפסגות החזקות, כדי להשוות בין שתי תמונות
    std::sort(peaks.begin(), peaks.end(), strongerFirst);
    std::printf("strongest peaks (fx, fy): amplitude\n");
    for (size_t k = 0; k < peaks.size() && k < 12; k++) {
        std::printf("  (%4d, %4d): %.4f\n", peaks[k].fx, peaks[k].fy, peaks[k].amplitude);
    }

    // תמונת הספקטרום: תדר 0 באמצע, ו-log כי ההבדלים בעוצמות ענקיים
    GrayImage picture;
    picture.width = width;
    picture.height = height;
    picture.pixels.resize(width * height);
    double brightest = 0.0;
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            int fx = col - width / 2;
            int fy = row - height / 2;
            if (fx < 0) { // עמודה שלא נשמרה: ל-(-fx,-fy) אותה עוצמה
                fx = -fx;
                fy = -fy;
            }
            int ky = (fy + height) % height;
            double value = std::log(1.0 + std::abs(spectrum[ky * columns + fx]));
            picture.pixels[row * width + col] = value;
            brightest = std::max(brightest, value);
        }
    }
    for (double& value : picture.pixels) {
        value /= brightest;
    }
    if (!saveGray(outPath, picture)) {
        std::printf("Cannot write %s\n", outPath);
        return 1;
    }
    std::printf("spectrum saved to %s\n", outPath);
    return 0;
}

// שחזור sinc: הספקטרום הקטן נכנס לספקטרום גדול מלא אפסים, ואז FFT הפוך
static int runReconstruct(const char* inPath, int size, const char* outPath) {
    GrayImage small;
    if (!loadGray(inPath, small)) return 1;
    if (small.width != small.height || small.width > size) {
        std::printf("The small image must be square and smaller than %d\n", size);
        return 1;
    }
    int n = small.width;
    int smallColumns = n / 2 + 1;
    int bigColumns = size / 2 + 1;
    std::vector<std::complex<double>> smallSpectrum = forwardFFT(small);
    std::vector<std::complex<double>> bigSpectrum(size * bigColumns, std::complex<double>(0.0, 0.0));

    for (int ky = 0; ky < n; ky++) {
        int fy = signedFrequency(ky, n);
        if (2 * std::abs(fy) == n) continue; // תדר נייקוויסט עצמו לא חד-משמעי, מדלגים
        int bigRow = (fy + size) % size;     // תדר שלילי עובר לסוף הספקטרום הגדול
        for (int kx = 0; kx < smallColumns; kx++) {
            if (2 * kx == n) continue;
            // FFTW לא מנרמל, אז מחלקים כאן פעם אחת
            bigSpectrum[bigRow * bigColumns + kx] = smallSpectrum[ky * smallColumns + kx] / double(n * n);
        }
    }

    GrayImage big;
    big.width = size;
    big.height = size;
    big.pixels.resize(size * size);
    fftw_plan plan = fftw_plan_dft_c2r_2d(size, size, reinterpret_cast<fftw_complex*>(bigSpectrum.data()),
                                          big.pixels.data(), FFTW_ESTIMATE);
    fftw_execute(plan);
    fftw_destroy_plan(plan);

    if (!saveGray(outPath, big)) {
        std::printf("Cannot write %s\n", outPath);
        return 1;
    }
    std::printf("reconstructed %dx%d -> %dx%d, saved to %s\n", n, n, size, size, outPath);
    return 0;
}

// כמה שתי תמונות באותו גודל שונות
static int runCompare(const char* pathA, const char* pathB) {
    GrayImage a, b;
    if (!loadGray(pathA, a) || !loadGray(pathB, b)) return 1;
    if (a.width != b.width || a.height != b.height) {
        std::printf("The images must have the same size\n");
        return 1;
    }
    double sum = 0.0;
    int wrongPixels = 0;
    for (size_t k = 0; k < a.pixels.size(); k++) {
        double difference = std::abs(a.pixels[k] - b.pixels[k]);
        sum += difference;
        if (difference > 0.1) wrongPixels++; // יותר מ-10% מהטווח: רואים בעין
    }
    std::printf("mean difference %.2f out of 255, pixels off by more than 10%%: %.2f%%\n",
                255.0 * sum / a.pixels.size(), 100.0 * wrongPixels / a.pixels.size());
    return 0;
}

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "";
    if (mode == "spectrum" && argc >= 4) {
        double threshold = (argc >= 5) ? std::atof(argv[4]) : 0.1;
        return runSpectrum(argv[2], argv[3], threshold);
    }
    if (mode == "reconstruct" && argc >= 5) {
        return runReconstruct(argv[2], std::atoi(argv[3]), argv[4]);
    }
    if (mode == "compare" && argc >= 4) {
        return runCompare(argv[2], argv[3]);
    }
    std::printf("usage:\n"
                "  fft.exe spectrum <image.png> <spectrum.png> [threshold]\n"
                "  fft.exe reconstruct <small.png> <size> <out.png>\n"
                "  fft.exe compare <a.png> <b.png>\n");
    return 1;
}
