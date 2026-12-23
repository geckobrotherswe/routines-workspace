# Opus 5.6: the trailer

An 88-second film rendered and scored entirely from C++ source. It uses no images, samples, fonts, libraries, GPU or network.
`ffmpeg` is used only to encode the result.

    ./render.sh              # 1080p30 -> opus-5.6-trailer.mp4
    ./render.sh 60 3840 trailer.mov   # 4K60; a .mov gets 24-bit PCM sound, an .mp4 gets AAC
    ./render.sh 60 1920      # 60 fps
    ./render.sh 30 3840      # 4K

Needs Linux, `clang++`, `ffmpeg` and a CPU with AVX-512. Rendering resumes from `build/seg-<width>-<fps>` if interrupted; delete that folder after changing any source.

| file | what it does |
|---|---|
| `simd.h` | 16-wide math, noise and vectors on AVX-512 |
| `engine.*` | threads, ray loop, photon splatting, bloom, god rays, film grain, tone mapping |
| `font.*` | the typeface, drawn from lines and arcs as distance fields |
| `prompt.cpp` | the cursor, the silence, the end card |
| `lines.cpp` | point, then string, then score, then landscape |
| `terrain.cpp` | 1.8 million raindrops of hydraulic erosion, shadowed fog, reflections |
| `light.cpp` | 2D spectral light transport through letters made of glass |
| `gravity.cpp` | photon geodesics around a Schwarzschild black hole; the word is lensed too |
| `infinity.cpp` | Apollonian sphere-inversion fractal |
| `life.cpp` | jellyfish made of points of light |
| `title.cpp` | the name |
| `score.cpp` | the synthesizer and the score: strings, formant choir, brass, drums, piano, convolution hall |
| `timeline.h` | the one clock that picture and sound share |
| `trailer.cpp` | the edit |

The theme is built on scale degrees 5 and 6. In D minor that is A and B flat; when the name appears it becomes A and B natural, in D major.
