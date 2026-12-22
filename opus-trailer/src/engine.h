// engine.h - framebuffer, threads, ray loop, light splatting, lens & film.
#pragma once
#include "simd.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

extern int W, H, NT, QUAL;          // resolution, threads, quality (1 = preview)
extern float FPS;
extern int FRAME;                    // current frame index (seeds all noise)
static inline float asp() { return (float)W / H; }

template <class Fn> void parFor(int n, Fn fn) {
  std::atomic<int> k{0};
  auto work = [&](int tid) { for (int i; (i = k++) < n;) fn(i, tid); };
  std::vector<std::thread> th;
  for (int t = 1; t < NT; t++) th.emplace_back(work, t);
  work(0);
  for (auto& t : th) t.join();
}

struct Frame {
  std::vector<float> c[3];
  float bar = 0;                     // letterbox: fraction of half-height hidden
  Frame() { for (auto& p : c) p.assign((size_t)W * H + 64, 0.f); }
  void clear() { for (auto& p : c) std::fill(p.begin(), p.end(), 0.f); }
  inline void add(int x, int y, f3 v) {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
    size_t i = (size_t)y * W + x; c[0][i] += v.x; c[1][i] += v.y; c[2][i] += v.z;
  }
  void scale(f3 k) {
    parFor(H, [&](int y, int) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; c[0][i] *= k.x; c[1][i] *= k.y; c[2][i] *= k.z; } });
  }
  int y0() const { return (int)(bar * 0.5f * H); }
  int y1() const { return H - y0(); }
};

struct Cam {
  f3 o, r, u, d; float fov;          // fov = tan(half vertical angle)
  static Cam look(f3 o, f3 at, float fov, float roll = 0) {
    Cam c; c.o = o; c.d = normalize(at - o); c.fov = fov;
    f3 r = normalize(cross(f3(0, 1, 0), c.d)), u = cross(c.d, r);
    float s = std::sin(roll), k = std::cos(roll);
    c.r = r * k + u * s; c.u = u * k - r * s; return c;
  }
  bool project(f3 p, float& sx, float& sy, float& z) const {
    f3 q = p - o; z = dot(q, d); if (z < 0.02f) return false;
    float k = 1.f / (z * fov); sx = dot(q, r) * k; sy = dot(q, u) * k; return true;
  }
};
struct Ray { V3 o, d; };
// camera ray with per-lane shutter time s in 0..1 between two camera poses
static inline Ray camRay(const Cam& a, const Cam& b, F s, F sx, F sy) {
  V3 o = mix((V3)a.o, (V3)b.o, s), r = mix((V3)a.r, (V3)b.r, s), u = mix((V3)a.u, (V3)b.u, s), d = mix((V3)a.d, (V3)b.d, s);
  F f = mix(F(a.fov), F(b.fov), s);
  return {o, normalize(d + r * (sx * f) + u * (sy * f))};
}

// Calls fn(sx, sy, shutter, jitter) -> V3 for every pixel, 16 wide, spp samples.
template <class Fn> void rays(Frame& fr, int spp, Fn fn) {
  int y0 = fr.y0(), y1 = fr.y1();
  parFor(y1 - y0, [&](int k, int) {
    int y = y0 + k;
    for (int x = 0; x < W; x += 16) {
      V3 acc(F(0.f));
      F px = iota() + F((float)x);
      I seed = lat(toI(px), I(y), I(FRAME));
      for (int s = 0; s < spp; s++) {
        I h1 = ihash(seed + I(s * 0x3779B9)), h2 = ihash(h1 + I(0x5bd1e995)), h3 = ihash(h2 + I(0x1b873593)), h4 = ihash(h3 + I(77));
        F jx = (F((float)(s & 1)) + h01(h1)) * F(spp > 1 ? .5f : 1.f), jy = (F((float)((s >> 1) & 1)) + h01(h2)) * F(spp > 2 ? .5f : 1.f);
        F tm = (F((float)((s * 5 + 2) % spp)) + h01(h3)) * F(1.f / spp);
        F sx = (px + jx) * F(2.f / H) - F(asp()), sy = F(1.f) - (F((float)y) + jy) * F(2.f / H);
        V3 col = fn(sx, sy, tm, h01(h4));
        acc += V3(vmin(col.x, 60.f), vmin(col.y, 60.f), vmin(col.z, 60.f));
      }
      acc = acc * F(1.f / spp);
      int n = std::min(16, W - x); M m = (M)((1u << n) - 1);
      size_t i = (size_t)y * W + x;
      _mm512_mask_storeu_ps(&fr.c[0][i], m, _mm512_add_ps(_mm512_loadu_ps(&fr.c[0][i]), acc.x.v));
      _mm512_mask_storeu_ps(&fr.c[1][i], m, _mm512_add_ps(_mm512_loadu_ps(&fr.c[1][i]), acc.y.v));
      _mm512_mask_storeu_ps(&fr.c[2][i], m, _mm512_add_ps(_mm512_loadu_ps(&fr.c[2][i]), acc.z.v));
    }
  });
}

// ---- light splatting: millions of photons, one buffer per thread ----
struct Splat {
  std::vector<std::vector<float>> b;
  Splat() { b.resize(NT); for (auto& v : b) v.assign((size_t)W * H * 4, 0.f); }
  void clear() { parFor(NT, [&](int i, int) { std::fill(b[i].begin(), b[i].end(), 0.f); }); }
  inline void px(int tid, float sx, float sy, __m128 col) {   // sx,sy in screen units
    int x = (int)((sx + asp()) * 0.5f * H + 1024) - 1024, y = (int)((1 - sy) * 0.5f * H + 1024) - 1024;
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
    float* p = &b[tid][((size_t)y * W + x) * 4];
    _mm_storeu_ps(p, _mm_add_ps(_mm_loadu_ps(p), col));
  }
  void resolve(Frame& f, float k) {
    k *= (H / 1080.f) * (H / 1080.f);
    parFor(H, [&](int y, int) {
      for (int x = 0; x < W; x++) {
        size_t i = (size_t)y * W + x; __m128 s = _mm_setzero_ps();
        for (auto& v : b) s = _mm_add_ps(s, _mm_loadu_ps(&v[i * 4]));
        alignas(16) float o[4]; _mm_store_ps(o, s);
        f.c[0][i] += o[0] * k; f.c[1][i] += o[1] * k; f.c[2][i] += o[2] * k;
      }
    });
  }
};
static inline __m128 rgb(f3 c) { return _mm_set_ps(0, c.z, c.y, c.x); }

// soft disc of light (dust, bokeh). r in screen units; energy conserved when r grows.
void disc(Frame& f, float sx, float sy, float r, f3 col, float edge = 0.25f);
void glow(Frame& f, float sx, float sy, float r, f3 col);   // 1/r^2 halo
void radial(Frame& f, float cx, float cy, float len, f3 tint, float keep, float thresh = 0);  // god rays

struct Film { float exposure = 1, bloom = 0.10f, streak = 0.02f, ca = 0.0012f, vig = 0.35f, grain = 0.018f, fade = 1, white = 0, sat = 1; float shx = 0, shy = 0, zoom = 1; };
void develop(Frame& f, const Film& s, std::vector<uint8_t>& out);
