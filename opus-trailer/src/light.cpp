// light.cpp - the word "light", made of glass. Photons of every wavelength are fired at it, one by one, and refract for real.
#include "scenes.h"
static f3 spectrum(float u) {      // u 0..1 = 700..400 nm, roughly CIE -> linear RGB, sums to white
  float l = 690 - 280 * u; auto g = [](float x, float m, float a, float b) { float t = (x - m) / (x < m ? a : b); return std::exp(-.5f * t * t); };
  float X = 1.056f * g(l, 599.8f, 37.9f, 31) + .362f * g(l, 442, 16, 26.7f) - .065f * g(l, 501.1f, 20.4f, 26.2f), Y = .821f * g(l, 568.8f, 46.9f, 40.5f) + .286f * g(l, 530.9f, 16.3f, 31.1f), Z = 1.217f * g(l, 437, 11.8f, 36) + .681f * g(l, 459, 26, 13.8f);
  f3 c(3.24f * X - 1.537f * Y - .499f * Z, -.969f * X + 1.876f * Y + .042f * Z, .056f * X - .204f * Y + 1.057f * Z);
  c = c + f3(.02f); return f3(std::max(c.x, 0.f) * 2.1f, std::max(c.y, 0.f) * 2.35f, std::max(c.z, 0.f) * 2.45f);
}
void sceneLight(Frame& f, float t, int cut, Film& film) {
  static TextTex g1(layout("light", .10f), .088f, 220), g2(layout("O", 0), .14f, 260), g3(layout("56", .2f), .10f, 220);
  const TextTex& G = cut == 1 ? g2 : cut == 2 ? g3 : g1;
  static std::unique_ptr<Splat> S; if (!S) S.reset(new Splat); S->clear();
  float zoom = cut ? 1.15f : mixf(.80f, .92f, easeIO(t / 6)), yo = cut == 1 ? .5f : cut == 2 ? .5f : .33f;     // glyph units -> screen
  const int B = 512; int per = (QUAL > 1 ? 2600 : 500) * (H > 1440 ? 1.6f : H > 650 ? 1.f : .5f);
  float on = cut ? 1 : easeOut(t / .35f, 2), flare = cut ? 0 : easeIn((t - 5.2f) / .8f, 3);
  parFor(B, [&](int b, int tid) {
    Rng r((uint64_t)FRAME * 7919 + b);
    for (int k = 0; k < per; k++) {
      float u = (k + r.f()) / per, tj = t + r.f() * .5f / FPS; f3 c = spectrum(u);
      float ior = 1.38f + .26f * u * u + .08f * u;                   // glass, with the dispersion turned up
      float x, y, a, w; int beam = b % 8;
      if (cut == 0) {
        float s1 = easeIO((tj - .2f) / 5.4f);
        if (beam < 5) { a = mixf(-.42f, .30f, s1) + .015f * std::sin(tj * 2.1f); float ty = mixf(.18f, -.02f, s1); x = -2.2f; y = ty - std::tan(a) * (2.2f - .62f); w = .035f + .05f * sstepf(2, 4, tj) + .30f * flare; c = c * 1.25f; }
        else if (beam < 7) { float o = sstepf(1.0f, 1.3f, tj); a = 3.14159f + mixf(.55f, -.32f, s1); x = 2.2f; y = .12f + std::tan(a) * (2.2f - .55f); w = .016f + .25f * flare; c = c * (o * 1.1f); }
        else { float o = sstepf(2.0f, 2.3f, tj); a = -1.5708f + mixf(-.35f, .45f, s1); y = 1.05f; x = mixf(-.5f, .6f, s1) - std::cos(a) / std::sin(a) * -1.05f * 0; w = .02f + .25f * flare; c = c * (o * 1.0f); }
      } else { a = (cut == 1 ? .1f : .5f) + tj * .8f + beam * .785398f * (cut == 1 ? 1 : .5f); x = -2.1f * std::cos(a); y = -2.1f * std::sin(a); float q = .25f * std::sin(tj * 2 + beam); x -= std::sin(a) * q; y += std::cos(a) * q; w = .02f; }
      float dx = std::cos(a), dy = std::sin(a), o = (r.f() * 2 - 1) * w; o += r.g() * w * .12f; x += -dy * o; y += dx * o;
      float x0 = x, y0 = y, I = on; bool in = false; float iz = 1 / zoom;
      auto D = [&](float px, float py) { return G.dist1(px * iz, py * iz + yo) * zoom; };
      auto seg = [&](float ax, float ay, float bx, float by, float inten) {  // scatter points along the path: this is what "seeing a beam" is
        float L = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); float n = L * (QUAL > 1 ? 34 : 34); int N = (int)n + (r.f() < n - (int)n);
        __m128 col = rgb(c * inten);
        for (int i = 0; i < N; i++) { float q = r.f(); S->px(tid, ax + (bx - ax) * q, ay + (by - ay) * q, col); }
      };
      for (int bounce = 0; bounce < 9; bounce++) {
        float tr = 0; bool hit = false; float s = in ? -1 : 1;
        for (int i = 0; i < 90; i++) { float d = s * D(x + dx * tr, y + dy * tr); if (d < .0006f && tr > .004f) { hit = true; break; } tr += std::max(d * .95f, .0012f); if (tr > 5) break; if (std::fabs(x + dx * tr) > 2.4f || std::fabs(y + dy * tr) > 1.3f) break; }
        float nx = x + dx * tr, ny = y + dy * tr; seg(x, y, nx, ny, I * (in ? 1.25f : 1)); if (!hit) break;
        const float e = .004f; float gx = D(nx + e, ny) - D(nx - e, ny), gy = D(nx, ny + e) - D(nx, ny - e), gl = std::sqrt(gx * gx + gy * gy) + 1e-9f; gx /= gl; gy /= gl;
        if (in) { gx = -gx; gy = -gy; } float ci = -(dx * gx + dy * gy); if (ci < 0) { ci = -ci; gx = -gx; gy = -gy; }
        float eta = in ? ior : 1 / ior, k2 = 1 - eta * eta * (1 - ci * ci), R = 1;
        if (k2 > 0) { float ct = std::sqrt(k2), rs = (eta * ci - ct) / (eta * ci + ct), rp = (ci - eta * ct) / (ci + eta * ct); R = .5f * (rs * rs + rp * rp); }
        if (r.f() < R) { dx += 2 * ci * gx; dy += 2 * ci * gy; x = nx + gx * .003f; y = ny + gy * .003f; }
        else { float q = eta * ci - std::sqrt(k2); dx = eta * dx + q * gx; dy = eta * dy + q * gy; x = nx - gx * .003f; y = ny - gy * .003f; in = !in; }
        I *= .965f;
      }
    }
  });
  S->resolve(f, 7.5f / (per * B / 512.f) * (1 + flare * 14.f) * (QUAL > 1 ? 1.f : 1.15f));
  float ed = cut ? .8f : sstepf(.2f, 1.4f, t);                       // glass edges catch a little ambient light
  parFor(H, [&](int y, int) { for (int x = 0; x < W; x++) {
    float sx = (x + .5f) * 2 / H - asp(), sy = 1 - (y + .5f) * 2 / H, d = G.dist1(sx / zoom, sy / zoom + yo) * zoom, p = 2.f / H;
    float e = std::exp(-std::fabs(d) / (p * 1.6f)) * .34f + (d < 0 ? .016f + .10f * std::exp(d / .012f) : 0); f.add(x, y, f3(.62f, .78f, 1.f) * (e * ed)); } });
  film.exposure = 1.1f; film.bloom = .20f; film.streak = .02f; film.vig = .2f; film.white = flare * flare * .0f;
}
