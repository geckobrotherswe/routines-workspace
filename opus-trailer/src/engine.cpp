#include "engine.h"

void disc(Frame& f, float sx, float sy, float r, f3 col, float edge) {
  float R = std::max(r * 0.5f * H, 0.7f), cx = (sx + asp()) * 0.5f * H, cy = (1 - sy) * 0.5f * H;
  float e = std::max(R * edge, 0.8f), ro = R + e * .5f;
  if (cx < -ro || cy < -ro || cx > W + ro || cy > H + ro) return;
  float k = (H / 1080.f) * (H / 1080.f) / (3.14159f * R * R);
  for (int y = std::max(0, (int)(cy - ro)); y <= std::min(H - 1, (int)(cy + ro)); y++)
    for (int x = std::max(0, (int)(cx - ro)); x <= std::min(W - 1, (int)(cx + ro)); x++) {
      float d = std::sqrt((x + .5f - cx) * (x + .5f - cx) + (y + .5f - cy) * (y + .5f - cy));
      float a = satf((ro - d) / e);
      if (a > 0) f.add(x, y, col * (a * k * (0.8f + 0.35f * satf(d / R))));
    }
}
void glow(Frame& f, float sx, float sy, float r, f3 col) {
  parFor(H, [&](int y, int) {
    float v = 1 - (y + .5f) * 2 / H - sy;
    for (int x = 0; x < W; x++) {
      float u = (x + .5f) * 2 / H - asp() - sx, d2 = (u * u + v * v) / (r * r);
      f.add(x, y, col * (1.f / (1 + d2 * std::sqrt(d2) + d2)));
    }
  });
}

// iterated radial blur: 3 passes of 8 taps = 512 effective samples
void radial(Frame& f, float cx, float cy, float len, f3 tint, float keep, float thresh) {
  int w = W / 2, h = H / 2;
  std::vector<float> a((size_t)w * h * 3), b(a.size());
  parFor(h, [&](int y, int) {
    for (int x = 0; x < w; x++) for (int k = 0; k < 3; k++) {
      size_t i = (size_t)(y * 2) * W + x * 2; auto& p = f.c[k];
      float v = (p[i] + p[i + 1] + p[i + W] + p[i + W + 1]) * .25f;
      a[((size_t)y * w + x) * 3 + k] = std::max(0.f, v - thresh);
    }
  });
  float px = (cx + asp()) * .25f * H, py = (1 - cy) * .25f * H, L = std::pow(1 - .93f * len, .125f), G = .857f * L;   // steps in a fixed ratio, so the passes interleave without gaps
  for (int pass = 0; pass < 3; pass++) {
    parFor(h, [&](int y, int) {
      for (int x = 0; x < w; x++) {
        float s[3] = {0, 0, 0}, wt = 0;
        for (int i = 0; i < 8; i++) {
          float t = std::pow(L, (float)i), X = px + (x - px) * t, Y = py + (y - py) * t;
          int xi = (int)std::floor(X), yi = (int)std::floor(Y); float fx = X - xi, fy = Y - yi, q = std::pow(G, (float)i);
          wt += q;
          if (xi < 0 || yi < 0 || xi >= w - 1 || yi >= h - 1) continue;
          const float* p = &a[((size_t)yi * w + xi) * 3];
          for (int k = 0; k < 3; k++) s[k] += q * mixf(mixf(p[k], p[k + 3], fx), mixf(p[k + w * 3], p[k + w * 3 + 3], fx), fy);
        }
        for (int k = 0; k < 3; k++) b[((size_t)y * w + x) * 3 + k] = s[k] / wt;
      }
    });
    a.swap(b); L = std::pow(L, .125f); G = std::pow(G, .125f);
  }
  float tt[3] = {tint.x, tint.y, tint.z};
  parFor(H, [&](int y, int) {
    float Y = clampf((y - .5f) * .5f, 0, h - 1.001f); int yi = (int)Y; float fy = Y - yi;
    for (int x = 0; x < W; x++) {
      float X = clampf((x - .5f) * .5f, 0, w - 1.001f); int xi = (int)X; float fx = X - xi;
      const float* p = &a[((size_t)yi * w + xi) * 3];
      for (int k = 0; k < 3; k++) {
        float v = mixf(mixf(p[k], p[k + 3], fx), mixf(p[k + w * 3], p[k + w * 3 + 3], fx), fy);
        float& d = f.c[k][(size_t)y * W + x]; d = d * keep + v * tt[k];
      }
    }
  });
}

struct Img { int w, h; std::vector<float> p; Img(int w, int h) : w(w), h(h), p((size_t)w * h) {} };
static Img down(const Img& a) {
  Img o(std::max(1, a.w / 2), std::max(1, a.h / 2));
  parFor(o.h, [&](int y, int) {
    static const float k[4] = {.125f, .375f, .375f, .125f};
    for (int x = 0; x < o.w; x++) {
      float s = 0;
      for (int j = 0; j < 4; j++) { int yy = std::min(std::max(y * 2 + j - 1, 0), a.h - 1);
        for (int i = 0; i < 4; i++) { int xx = std::min(std::max(x * 2 + i - 1, 0), a.w - 1); s += k[i] * k[j] * a.p[(size_t)yy * a.w + xx]; } }
      o.p[(size_t)y * o.w + x] = s;
    }
  });
  return o;
}
static void upAdd(Img& d, const Img& s, float ks, float kd) {  // d = d*kd + up(s)*ks
  parFor(d.h, [&](int y, int) {
    float Y = clampf((y + .5f) * s.h / d.h - .5f, 0, s.h - 1.001f); int yi = (int)Y; float fy = Y - yi; int y1 = std::min(yi + 1, s.h - 1);
    for (int x = 0; x < d.w; x++) {
      float X = clampf((x + .5f) * s.w / d.w - .5f, 0, s.w - 1.001f); int xi = (int)X; float fx = X - xi; int x1 = std::min(xi + 1, s.w - 1);
      float v = mixf(mixf(s.p[(size_t)yi * s.w + xi], s.p[(size_t)yi * s.w + x1], fx), mixf(s.p[(size_t)y1 * s.w + xi], s.p[(size_t)y1 * s.w + x1], fx), fy);
      float& o = d.p[(size_t)y * d.w + x]; o = o * kd + v * ks;
    }
  });
}

void develop(Frame& f, const Film& s, std::vector<uint8_t>& out) {
  out.resize((size_t)W * H * 3);
  int by0 = f.y0(), by1 = f.y1();
  std::vector<Img> bl;                                   // bloom result per channel (half res)
  std::vector<Img> st;                                   // anamorphic streak
  for (int k = 0; k < 3; k++) {
    Img full(W, H);
    std::copy(f.c[k].begin(), f.c[k].begin() + (size_t)W * H, full.p.begin());
    std::vector<Img> py; py.push_back(down(full));
    int lv = 7 + std::max(0, (int)std::lround(std::log2(H / 1080.f))), sk = lv - 6; for (int i = 1; i < lv; i++) py.push_back(down(py.back()));   // same glow at any resolution
    Img q = py[sk];                                      // streak from quarter res (of 1080p)
    parFor(q.h, [&](int y, int) {
      float* r = &q.p[(size_t)y * q.w]; std::vector<float> a(r, r + q.w), b(r, r + q.w);
      float dec = std::pow(0.955f, 480.f / q.w);
      for (float& v : a) v = std::max(0.f, v - 2.2f);
      b = a;
      for (int x = 1; x < q.w; x++) a[x] += a[x - 1] * dec;
      for (int x = q.w - 2; x >= 0; x--) b[x] += b[x + 1] * dec;
      for (int x = 0; x < q.w; x++) r[x] = (a[x] + b[x]) * (1 - dec);
    });
    st.push_back(q);
    for (int i = lv - 1; i >= sk; i--) upAdd(py[i - 1], py[i], 1.05f, 0.75f);
    for (int i = sk - 1; i > 0; i--) upAdd(py[i - 1], py[i], 1.f, 0.f);
    bl.push_back(py[0]);
  }
  float bn = 0.24f * s.bloom / 0.10f * 0.10f / 0.24f * 0.42f;
  const float stc[3] = {1.0f, 0.62f, 0.45f};
  parFor(H, [&](int y, int tid) {
    Rng rng((uint64_t)FRAME * 100003 + y);
    for (int x = 0; x < W; x++) {
      uint8_t* o = &out[((size_t)y * W + x) * 3];
      if (y < by0 || y >= by1) { o[0] = o[1] = o[2] = 0; continue; }
      float u = ((x + .5f) * 2 / H - asp()) / s.zoom + s.shx, v = ((y + .5f) * 2 / H - 1) / s.zoom + s.shy, r2 = (u * u + v * v) / (asp() * asp() + 1);
      float c[3];
      for (int k = 0; k < 3; k++) {
        float q = 1 + (k - 1) * s.ca * -r2 * 2;
        float X = clampf((u * q + asp()) * .5f * H - .5f, 0, W - 1.001f), Y = clampf((v * q + 1) * .5f * H - .5f, 0, H - 1.001f);
        int xi = (int)X, yi = (int)Y; float fx = X - xi, fy = Y - yi; const float* p = &f.c[k][(size_t)yi * W + xi];
        float val = mixf(mixf(p[0], p[1], fx), mixf(p[W], p[W + 1], fx), fy);
        auto smp = [&](const Img& g) {
          float X2 = clampf((X + .5f) * g.w / W - .5f, 0, g.w - 1.001f), Y2 = clampf((Y + .5f) * g.h / H - .5f, 0, g.h - 1.001f);
          int a = (int)X2, b = (int)Y2; float g1 = X2 - a, g2 = Y2 - b; const float* t = &g.p[(size_t)b * g.w + a];
          return mixf(mixf(t[0], t[1], g1), mixf(t[g.w], t[g.w + 1], g1), g2);
        };
        c[k] = (val * (1 - s.bloom) + smp(bl[k]) * bn + smp(st[k]) * s.streak * stc[k]);
        c[k] *= s.exposure * (1 - s.vig * satf(r2 * 1.1f) * (0.4f + 0.6f * r2));
      }
      float L = .2126f * c[0] + .7152f * c[1] + .0722f * c[2];
      for (float& q : c) q = std::max(0.f, L + (q - L) * s.sat);
      // ACES (Hill fit)
      float a0 = .59719f * c[0] + .35458f * c[1] + .04823f * c[2], a1 = .07600f * c[0] + .90834f * c[1] + .01566f * c[2], a2 = .02840f * c[0] + .13383f * c[1] + .83777f * c[2];
      auto rrt = [](float v) { v *= 1.15f; return (v * (v + .0245786f) - .000090537f) / (v * (.983729f * v + .4329510f) + .238081f); };
      a0 = rrt(a0); a1 = rrt(a1); a2 = rrt(a2);
      c[0] = 1.60475f * a0 - .53108f * a1 - .07367f * a2; c[1] = -.10208f * a0 + 1.10813f * a1 - .00605f * a2; c[2] = -.00327f * a0 - .07276f * a1 + 1.07602f * a2;
      float gr = rng.g();
      for (int k = 0; k < 3; k++) {
        float q = satf(c[k]) * s.fade; q = mixf(q, 1, s.white);
        q = q <= .0031308f ? 12.92f * q : 1.055f * std::pow(q, 1 / 2.4f) - .055f;
        q += (gr * .8f + rng.g() * .35f) * s.grain * (0.25f + 1.0f * std::sqrt(q) * (1.15f - q)) * std::min(1.f, .35f + s.fade);
        q += (rng.f() - .5f) / 255.f;
        o[k] = (uint8_t)clampf(q * 255.f + .5f, 0, 255);
      }
    }
  });
}
