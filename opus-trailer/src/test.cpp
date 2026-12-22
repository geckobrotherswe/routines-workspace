#include "scenes.h"
int W = 1920, H = 1080, NT = 4, QUAL = 2, FRAME = 0; float FPS = 30;
#include <chrono>
// scene tester: ./t <scene> <cut> <w> <qual> t0 t1 ... -> writes ppm per t
int main(int c, char** v) {
  std::string s = v[1]; int cut = atoi(v[2]); W = atoi(v[3]); H = W * 9 / 16; QUAL = atoi(v[4]);
  for (int i = 5; i < c; i++) {
    float t = atof(v[i]); FRAME = (int)(t * 30); Frame f; Film fm; f.bar = .2553f; auto T = std::chrono::steady_clock::now();
    if (s == "gravity") sceneGravity(f, t, cut, fm); if (s == "infinity") sceneInfinity(f, t, cut, fm); if (s == "terrain") sceneTerrain(f, t, cut, fm);
    if (s == "light") sceneLight(f, t, cut, fm); if (s == "life") sceneLife(f, t, cut, fm); if (s == "title") f.bar = 0, sceneTitle(f, t, fm);
    if (s == "prompt") scenePrompt(f, t, fm); if (s == "point") scenePoint(f, t, fm); if (s == "silence") sceneSilence(f, t, fm);
    double a = std::chrono::duration<double>(std::chrono::steady_clock::now() - T).count();
    std::vector<uint8_t> o; develop(f, fm, o); double b = std::chrono::duration<double>(std::chrono::steady_clock::now() - T).count();
    fprintf(stderr, "%s %d t=%.2f render %.2fs post %.2fs\n", s.c_str(), cut, t, a, b - a);
    char n[256]; snprintf(n, 256, "%s/%s_%d_%05.2f.ppm", getenv("OUT"), s.c_str(), cut, t); FILE* p = fopen(n, "wb"); fprintf(p, "P6\n%d %d\n255\n", W, H); fwrite(o.data(), 1, o.size(), p); fclose(p);
  }
}
