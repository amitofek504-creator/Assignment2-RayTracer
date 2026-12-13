# Bonus - sampling and reconstruction with the FFT

A checkerboard-only scene is ray traced densely, its 2D FFT gives the highest frequency that matters, the Nyquist rate gives how many rays are really needed, and the scene is ray traced again with only that many rays. The two spectra are compared, and the low-resolution image is reconstructed back to full size.

![results](results/montage.png)

## The scene

`src/res/scenes/checker.txt`: one plane facing the camera at z = -4, with a directional light from the side. Facing the camera keeps the pattern exactly periodic on the screen (a tilted plane gets denser towards the horizon and has no highest frequency). The side light keeps the specular highlight out of the picture, so the image is just the checkerboard: light squares 0.68, dark squares 0.34.

The camera is the Phase 1 camera. At z = -4 the screen covers 4 world units, and with the default square size of 0.5 one period (a light and a dark square) is 1 unit, so exactly **4 periods** fit across the image. A whole number of periods means no spectral leakage in the dense render.

## Build

```
cd Part1-Cpp
make
g++ -std=c++17 -Wall -I./include fft/fft.cpp src/stb_image.cpp src/stb_image_write.cpp -L./lib/windows -lfftw3-3 -o bin/fft.exe
copy lib\windows\libfftw3-3.dll bin\
```

In VS Code: the task **Bonus: Build FFT tool**. The tool is outside `src/` on purpose: the Makefile compiles every file in `src/`, and a second `main` would break the ray tracer's build.

## The steps

Run from `Part1-Cpp/bin`, in PowerShell or cmd. Each command is one step from the assignment.

| Step | Command |
| --- | --- |
| 1. Ray trace the scene | `.\main.exe res/scenes/checker.txt out/fft/checker_1000.png` |
| 2-3. FFT, max frequency, Nyquist | `.\fft.exe spectrum out/fft/checker_1000.png out/fft/spectrum_1000.png 0.1` |
| 4. Ray trace at that rate | `.\main.exe res/scenes/checker.txt out/fft/checker_73.png --size 73` |
| 5. FFT again | `.\fft.exe spectrum out/fft/checker_73.png out/fft/spectrum_73.png` |
| 6. Compare (reconstruct and measure) | `.\fft.exe reconstruct out/fft/checker_73.png 1000 out/fft/rebuilt_73.png` then `.\fft.exe compare out/fft/checker_1000.png out/fft/rebuilt_73.png` |

`--checker S` changes the square size.

## How the tool works

- **FFT.** The image is turned to grey and passed to `fftw_plan_dft_r2c_2d`. A real image's spectrum is symmetric (the value at -f is the conjugate of the value at f), so FFTW returns only H x (W/2 + 1) values. Each value is divided by W*H, so that a cosine of amplitude A shows up as A/2 whatever the image size. That makes spectra of different sizes comparable.
- **Highest frequency.** A checkerboard is a product of two square waves. A square wave has infinitely many odd harmonics, falling off like 1/k, so strictly there is no highest frequency, and we have to choose a threshold. A frequency counts if its amplitude is at least 10% of the strongest one (the argument `0.1`).
- **Nyquist.** To capture a frequency of f cycles across the image, more than 2f samples are needed across it. So N = 2*f_max + 1 rays per row and per column, N^2 rays in all. Making N odd also means that no frequency falls exactly on the Nyquist limit, where a cosine and a sine cannot be told apart.
- **Reconstruction.** The spectrum of the small image is copied into the middle of a larger spectrum filled with zeros (zero padding), and an inverse FFT (`fftw_plan_dft_c2r_2d`) is run. This is ideal sinc interpolation: the same frequencies, sampled on a denser grid.

## Results (square size 0.5)

**Steps 2-3.** The spectrum of the 1000 x 1000 render has peaks only at odd multiples of 4 cycles per image, exactly as theory predicts:

| Frequency (fx, fy) | Amplitude | Ratio to the strongest |
| --- | --- | --- |
| (4, 4) | 0.0691 | 1 |
| (4, 12) | 0.0231 | 1/3 |
| (4, 20) | 0.0138 | 1/5 |
| (4, 28) | 0.0099 | 1/7 |
| (4, 36) | 0.0077 | 1/9 |

Theory gives the strongest one too: half the light/dark difference is 0.169, and the square-wave coefficients give 0.169 * (4/pi)^2 / 4 = 0.0686. Measured: 0.0691.

With the 10% threshold the highest frequency is **36** cycles per image (the 9th harmonic). The Nyquist rate is therefore N = 2*36 + 1 = **73** rays per side, **5,329 rays instead of 1,000,000** (188 times fewer).

**Steps 4-5.** The spectrum of the 73 x 73 render has the same peaks at the same frequencies with the same amplitudes: (4, 4) 0.0691, (4, 12) 0.0231, (4, 20) 0.0139, (4, 28) 0.0099. Everything up to frequency 36 was captured. The faint cross-shaped lines in its spectrum appear because a square is now 9.125 samples wide, so the square edges no longer fall between samples.

**Step 6.** Reconstruction error against the 1000 x 1000 render, for several N:

| N | Rays | Mean difference (out of 255) | Pixels off by more than 10% |
| --- | --- | --- | --- |
| 7 | 49 | 50.2 | 75.1% |
| 9 | 81 | 50.0 | 74.8% |
| 41 | 1,681 | 21.9 | 26.6% |
| **73** | **5,329** | **14.2** | **14.5%** |
| 153 | 23,409 | 7.8 | 6.6% |
| 301 | 90,601 | 4.4 | 3.2% |

- **Below Nyquist (N = 7 < 2*4):** aliasing. The ray-traced image shows a different pattern, and its spectrum has its main peak at **3** cycles instead of 4: the frequency 4 folded to 7 - 4 = 3. More rays per pixel cannot repair this after the fact: the wrong frequency is already in the samples.
- **N = 9:** the fundamental is in the right place, but the 3rd harmonic (12) folds to 12 - 9 = 3, where a peak of amplitude 0.0243 appears (~ 1/3 of the fundamental, as expected).
- **N = 73:** the reconstruction has the correct squares, with faint ripples near the edges. That is the Gibbs phenomenon: the harmonics above 36 were left out on purpose, so the edges cannot be perfectly sharp.
- **The error keeps falling as N grows**, but never reaches zero, because a sharp edge has frequencies all the way up. The threshold is a trade-off between the number of rays and how sharp the edges must be.

## Changing the square size

With `--checker 0.1` the squares are 5 times smaller. The fundamental becomes 20 cycles per image, the 10% threshold gives 180, and Nyquist needs N = 361, so **130,321 rays**. The 361 x 361 spectrum again has the same peaks as the dense one ((20, 20) 0.0691, (20, 60) 0.0230). The number of rays grows like 1 / size^2: 5 times smaller squares need 25 times more rays.

Note: the checkerboard function from the assignment adds 0.5 to negative coordinates. That keeps the pattern regular across x = 0 only when 0.5 / size is odd (0.5, 0.1, ...). With 0.25, for example, the two squares on either side of the axis get the same colour and merge into one double-width square.

## Connection to the main scenes

In scene41 the plane is tilted, so far away its squares become smaller than a pixel. There the pattern's frequency is above the image's Nyquist limit, and the far squares alias into stripes. That is why scene41 differs most from its reference image: a shift of a fraction of a pixel changes which squares the samples land on.
