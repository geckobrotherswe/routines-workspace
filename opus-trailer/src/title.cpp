// title.cpp - the name. Letters are lit as polished metal straight from their distance field; three million sparks leave them.
#include "scenes.h"
void sceneTitle(Frame& f, float t, Film& film) {
  static TextTex T(layout("Opus 5.6", .055f), .066f, 420, .35f); static std::unique_ptr<Splat> S; if (!S) S.reset(new Splat); S->clear();
  static std::vector<f3> pts; if (pts.empty()) { Rng r(8); while (pts.size() < 400000) { float x = (r.f() - .5f) * (T.width + .3f), y = r.f() * 1.6f - .45f; if (T.dist1(x, y) < 0) pts.push_back(f3(x, y, r.f())); } }
  float hit = std::exp(-t * 1.9f), hit2 = std::exp(-t * 7.f), sz = .50f * (1 + .10f * easeOut(t / 12, 1.6f) - .10f * hit2), yb = -.14f, px = 2.f / H;
  float reveal = 1;
  // light behind the letters
  glow(f, 0, .06f, .10f + .5f * hit, CLAY * (.05f + 1.0f * hit * hit)); 
  int n = QUAL > 1 ? 5200000 : 1300000; float sh = .5f / FPS + .02f * hit;
  parFor(64, [&](int b, int tid) { Rng r((uint64_t)FRAME * 29 + b); for (int i = 0; i < n / 64; i++) {
    uint32_t id = r.u() % 400000; f3 p = pts[id]; float a = hf(id * 6 + 1), c = hf(id * 6 + 2), d = hf(id * 6 + 3), e = hf(id * 6 + 4), tt = t + r.f() * sh;
    float x = p.x * .5f, y = p.y * .5f + yb, z = 0, k = 1.1f + 1.3f * a, tr = (1 - std::exp(-k * tt)) / k, sp = std::pow(c, 3.f) * 7.5f + .10f, an = std::atan2(y - .05f, x) + (d - .5f) * 1.5f, vz = (e - .62f) * 2.6f * sp * .5f;
    float dr = .10f * tt; x += std::cos(an) * sp * tr * .62f + dr * noise1(p.x * 3 + tt * .25f + a * 2, 1); y += std::sin(an) * sp * tr * .5f + dr * noise1(p.y * 3 + tt * .25f + c * 2, 2) + .020f * tt * a; z = vz * tr;
    float w = 2.6f + z; if (w < .12f) continue; float q = 2.6f / w, coc = std::fabs(q - 1) * .010f, A = r.f() * 6.2831853f, R = std::sqrt(r.f()) * coc; float life = std::exp(-tt * (.16f + .5f * d)), tw = .55f + .9f * std::pow(.5f + .5f * std::sin(tt * (3 + 9 * e) + a * 40), 3.f);
    f3 col = mix(mix(f3(1.f, .80f, .55f), CLAY * 1.2f, satf(tt * .5f + a * .5f)), f3(.55f, .16f, .10f), satf(tt * .10f * d)); S->px(tid, x * q + std::cos(A) * R + r.g() * .0006f, y * q + std::sin(A) * R + r.g() * .0006f, rgb(col * (life * tw))); } });
  S->resolve(f, 4.2e6f / n * (.21f + 1.3f * hit));
  // letters
  float la = -1.2f + t * .22f;
  std::vector<float> mask((size_t)W * H, 0.f);
  parFor(H, [&](int y, int) { for (int x = 0; x < W; x++) {
    float sx = (x + .5f) * px - asp(), sy = 1 - (y + .5f) * px, u = sx / sz, v = (sy - yb) / sz; if (std::fabs(u) > T.width * .5f + .3f || v < -.6f || v > 1.3f) continue;
    float d = T.dist1(u, v), pw = px / sz, cov = satf(.5f - d / pw); if (cov <= 0) continue;
    const float e = .006f; float gx = T.dist1(u + e, v) - T.dist1(u - e, v), gy = T.dist1(u, v + e) - T.dist1(u, v - e), gl = std::sqrt(gx * gx + gy * gy) + 1e-6f; gx /= gl; gy /= gl;
    float s = satf(-d / .066f), k = std::pow(1 - s, 1.5f) * .92f, nx = gx * k, ny = gy * k, nz = std::sqrt(std::max(0.f, 1 - nx * nx - ny * ny));
    float rx = 2 * nz * nx + u * .10f, ry = 2 * nz * ny + v * .10f, rz = 2 * nz * nz - 1;
    auto strip = [](float a, float w) { return std::exp(-a * a / (w * w)); };
    f3 c = f3(.86f, .80f, .70f) * (.42f + .26f * ry) + f3(1.f, .93f, .82f) * (1.9f * strip(ry - .72f + .1f * rx, .20f)) + CLAY * (1.5f * strip(ry + .78f, .26f)) + f3(.45f, .62f, .85f) * (.42f * strip(rx + .85f, .22f)) + f3(1.f, .7f, .42f) * (.8f * strip(rx - .88f, .2f));
    float sw = u * .42f - la + v * .16f; c = c + f3(1.f, .9f, .75f) * (1.5f * std::exp(-sw * sw * 26) * (.35f + .65f * rz)); c = c + f3(1.f, .75f, .5f) * (9.f * hit2 + 1.3f * hit);
    size_t i = (size_t)y * W + x; float bg = 1 - cov; f.c[0][i] = f.c[0][i] * bg + c.x * cov; f.c[1][i] = f.c[1][i] * bg + c.y * cov; f.c[2][i] = f.c[2][i] * bg + c.z * cov; mask[i] = cov;
  } });
  // god rays: blur the light radially from a slowly drifting source, keep the letters crisp in front
  Frame g; g.c[0] = f.c[0]; g.c[1] = f.c[1]; g.c[2] = f.c[2]; float lx = .30f * std::sin(t * .21f - .5f), ly = .12f;
  radial(g, lx, ly, .62f + .25f * hit, f3(1.f, .60f, .36f) * (.42f + 1.7f * hit * hit), 0, .16f);
  parFor(H, [&](int y, int) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; float k = 1 - .93f * mask[i]; for (int c = 0; c < 3; c++) f.c[c][i] += g.c[c][i] * k; } });
  auto small = [&](const char* s, float a, float y, float size, float tr, f3 c, float w) { Text L = layout(s, tr); drawText(f, L, 0, y, size, w, c, [&](int i) { GA q; float m = std::fabs(i - L.size() * .5f), d = t - a - m * .045f; q.a = sstepf(0, .8f, d); q.blur = .35f * (1 - easeOut(d / .9f)); q.dx = (i - L.size() * .5f) * .012f * t; return q; }); };
  small("claude", 1.4f, .53f, .072f, .42f, f3(1.f, .62f, .44f) * 1.35f, .040f);
  small("opus, noun.  a work.", 4.0f, -.55f, .062f, .10f, IVORY * .85f, .036f);
  float out = sstepf(10.9f, 12.f, t); film.fade = 1 - out;
  film.white = std::exp(-t * 9.f) * .92f; film.exposure = 1 + .8f * hit * hit; film.bloom = .17f; film.streak = .05f + .12f * hit; film.ca = .0015f + .007f * hit; film.vig = .45f;
  film.shx = noise1(t * 21, 4) * .010f * hit; film.shy = noise1(t * 23, 5) * .010f * hit; film.zoom = 1;
}
