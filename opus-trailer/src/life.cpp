// life.cpp - jellyfish made only of points of light. Translucency is free: photons simply add up.
#include "scenes.h"
static float beatPhase(float t, float per, float off) { float x = t / per + off; return x - std::floor(x); }
static float squeeze(float p) { return p < .30f ? easeIO(p / .30f) : 1 - easeIO((p - .30f) / .70f); }   // quick contraction, slow recovery
struct Jelly { f3 pos; float size, yaw, tilt, per, off, speed, seed; f3 core, skin; float light; };
static f3 bodyAt(const Jelly& j, float t) {       // swims in pulses
  float x = t / j.per + j.off, fl = std::floor(x), p = x - fl, trav = fl + (p < .30f ? p * .5f : .15f + (1 - std::pow(1 - (p - .30f) / .70f, 2.2f)) * .85f);
  float y = (trav - j.off) * j.per * j.speed;
  return j.pos + f3(std::sin(t * .31f + j.seed) * .16f, 1, 0) * 1.f * f3(1, y, 1) + f3(std::sin(j.tilt) * -y * .6f, 0, std::cos(t * .23f + j.seed * 2) * .12f);
}
static f3 rotv(f3 p, float yaw, float tilt) { float c = std::cos(yaw), s = std::sin(yaw); p = f3(p.x * c - p.z * s, p.y, p.x * s + p.z * c); c = std::cos(tilt); s = std::sin(tilt); return f3(p.x * c - p.y * s, p.x * s + p.y * c, p.z); }
static f3 bell(float u, float ph, float q) {      // u 0 apex .. 1 rim, q = contraction
  float a = u * mixf(1.62f, 1.42f, q), r = std::sin(a) * mixf(1.0f, .74f, q * (.25f + .75f * u * u)), y = std::cos(a) * mixf(.72f, .98f, q);
  float lap = u * u * u * u; r *= 1 + lap * .035f * std::cos(ph * 16); y += lap * .05f * std::cos(ph * 16); return f3(std::cos(ph) * r, y, std::sin(ph) * r);
}
void sceneLife(Frame& f, float t, int cut, Film& film) {
  static std::unique_ptr<Splat> S; if (!S) S.reset(new Splat); S->clear();
  static TextTex word(layout("life", .10f), .045f, 160); static std::vector<f3> wp;
  if (wp.empty()) { Rng r(5); while (wp.size() < 60000) { float x = (r.f() - .5f) * (word.width + .3f), y = r.f() * 1.5f - .4f; if (word.dist1(x, y) < 0) wp.push_back(f3(x, y - .36f, 0)); } }
  Cam cam;
  if (cut == 1) cam = Cam::look(f3(.5f - t * .1f, -2.3f + t * .5f, -1.6f), f3(0, 1.2f + t * .3f, .3f), .75f, .3f);
  else if (cut == 2) cam = Cam::look(f3(1.5f, .9f + t * .4f, -1.7f), f3(.1f, .3f + t * .4f, 0), .42f, -.2f);
  else { float k = easeIO(t / 6.5f); cam = Cam::look(f3(mixf(-1.0f, 1.3f, k), mixf(-.75f, .55f, k), mixf(-2.7f, -4.0f, k)), f3(mixf(.30f, .55f, k), mixf(.05f, .85f, k), 0), .46f, mixf(.12f, -.05f, k)); }
  float focus = std::sqrt(dot(cam.o, cam.o)) - .3f, ap = .028f;
  if (cut == 1) focus = 2.6f; if (cut == 2) focus = 2.f;
  // water: deep teal with a soft light far above
  rays(f, 1, [&](F sx, F sy, F, F j) {
    V3 d = normalize((V3)cam.d + (V3)cam.r * (sx * F(cam.fov)) + (V3)cam.u * (sy * F(cam.fov))); F u = sat(d.y * F(.75f) + F(.42f));
    V3 c = mix(V3(F(.0012f), F(.0045f), F(.011f)), V3(F(.008f), F(.050f), F(.078f)), u * u);
    F a = atan2v(d.x - F(.12f), F(1.15f) - d.y) * F(9.f), sh = vnoise(V3(a, F(t * .25f), F(3.f))) * vnoise(V3(a * F(2.3f), F(t * .4f), F(9.f)));   // shafts
    return c * (F(.65f) + sh * F(2.8f) * u) * (F(.94f) + j * F(.12f));
  });
  std::vector<Jelly> js;
  js.push_back({f3(-.15f, -.55f, 0), 1.f, .3f, -.16f, 1.f, .70f, .20f, 1.7f, f3(1.0f, .33f, .14f), f3(.34f, .62f, 1.0f), 1.f});
  for (int i = 0; i < 15; i++) {
    float a = hf(i * 5 + 1), b = hf(i * 5 + 2), c = hf(i * 5 + 3), d = hf(i * 5 + 4), z = 1.6f + 7.f * b;
    js.push_back({f3((a - .5f) * (3.4f + z * 1.3f), -2.4f + c * 4.0f - .1f * z, z), .30f + .50f * d, a * 6, (c - .5f) * .7f, i % 3 ? 2.f : 1.f, std::floor(d * 4) / 4 + .70f, .11f + .1f * a, a * 50, i % 4 == 0 ? f3(.35f, .9f, 1.f) : f3(1, .30f + .2f * a, .16f), i % 3 == 0 ? f3(1.f, .42f, .42f) : f3(.30f, .60f, 1.f), .8f / (1 + z * .12f)});
  }
  js.push_back({f3(-1.75f, -1.5f, -1.5f), .42f, 1, .35f, 1.f, .70f, .22f, 9, f3(1, .4f, .2f), f3(.5f, .6f, 1), .55f});
  for (size_t ji = 0; ji < js.size(); ji++) {
    const Jelly& j = js[ji]; bool hero = ji == 0; float q8 = QUAL > 1 ? (H > 1440 ? 2.f : 1.f) : .35f; int blocks = 64; int total = (int)((hero ? 5200000 : 420000 + 900000 * j.size * j.size / (1 + j.pos.z * .3f)) * q8);
    float e = j.light * (hero ? 1.55f : .30f * j.size * 2) / total * 1000;
    float zc = dot(bodyAt(j, t) - cam.o, cam.d); if (zc < .3f) continue;
    parFor(blocks, [&](int b, int tid) {
      Rng r((uint64_t)FRAME * 131 + ji * 9973 + b * 77);
      auto put = [&](f3 p, float tt, f3 c) {
        f3 w = bodyAt(j, tt) + rotv(p, j.yaw + tt * .10f, j.tilt + .05f * std::sin(tt * .7f + j.seed)) * j.size;
        float A = std::sqrt(r.f()) * ap, B = r.f() * 6.2831853f, lx = std::cos(B) * A, ly = std::sin(B) * A;      // thin lens
        f3 o = w - cam.o; float z = dot(o, cam.d); if (z < .15f) return; float k = 1 / (z * cam.fov), s = (1 - z / focus) ;
        float sx = (dot(o, cam.r) + lx * s) * k, sy = (dot(o, cam.u) + ly * s) * k; float fog = std::exp(-z * .10f);
        S->px(tid, sx + r.g() * .0006f, sy + r.g() * .0006f, rgb(c * (e * fog)));
      };
      for (int i = 0; i < total / blocks; i++) {
        float tt = t + r.f() * .5f / FPS, q = squeeze(beatPhase(tt, j.per, j.off)), s = r.f();
        float glow = 1 + 1.6f * std::exp(-beatPhase(tt, j.per, j.off) * 4.f);
        if (s < .34f) {                                           // bell: two thin shells
          float u = std::acos(1 - r.f()) / 1.5708f, ph = r.f() * 6.2831853f, in = r.f() < .4f ? .90f : 1.f; f3 p = bell(u, ph, q); p = f3(p.x * in, p.y * in - (1 - in) * .3f, p.z * in);
          float tex = .55f + .9f * std::pow(.5f + .5f * noise1(ph * 9 + 40, 3) * noise1(u * 14 + j.seed, 4), 2.f); put(p, tt, mix(j.skin, j.core, .12f + .25f * u * u) * (tex * (1.5f + 1.3f * u * u)));
        } else if (s < .47f) {                                    // radial canals
          int n = 32, k = (int)(r.f() * n); float u = .16f + .84f * r.f(), ph = (k + .5f) * 6.2831853f / n + .03f * std::sin(u * 9 + k) + r.g() * .0035f / (u + .1f); put(bell(u, ph, q) * .985f, tt, mix(j.skin, j.core, k % 2 ? .75f : .25f) * (k % 2 ? 1.5f : .9f));
        } else if (s < .54f) {                                    // glowing margin
          float ph = r.f() * 6.2831853f; f3 p = bell(1.f + r.g() * .008f, ph, q); float bead = std::pow(.5f + .5f * std::cos(ph * 48), 6.f); put(p, tt, j.core * (1.0f + 5.f * bead) * glow);
        } else if (s < .64f) {                                    // four-leaf core
          int k = r.u() & 3; float a = r.f() * 6.2831853f, rr = .15f + r.g() * .022f, ce = 1.5708f * k + .4f; float cx = std::cos(ce) * .20f + std::cos(a) * rr, cz = std::sin(ce) * .20f + std::sin(a) * rr;
          put(f3(cx, .50f + .014f * std::cos(a * 6) + r.g() * .02f + q * .14f, cz) * mixf(1, .86f, q), tt, j.core * (2.3f * glow));
        } else if (s < .80f) {                                    // frilled oral arms trailing with delay
          int k = r.u() & 3; float v = std::pow(r.f(), .8f), dl = v * .9f, L = 2.1f * v, td = tt - dl; float qd = squeeze(beatPhase(td, j.per, j.off));
          float a = 1.5708f * k + .4f + .5f * std::sin(v * 3 - tt * .8f + k), wd = (.10f + .10f * std::sin(v * 3.1416f)) * (1 - v * .7f), wv = r.f() * 2 - 1;
          float fr = std::sin(v * 38 + k * 2 + wv * 2 - tt * 2.2f) * wd * .55f * std::fabs(wv);
          f3 p(std::cos(a) * (.13f + .10f * v) + wv * wd * std::cos(a + 1.57f + v * 5) + fr * std::cos(a), .34f - L + qd * .13f, std::sin(a) * (.13f + .10f * v) + wv * wd * std::sin(a + 1.57f + v * 5) + fr * std::sin(a));
          p.x += .16f * v * std::sin(v * 4.2f - tt * 1.5f + k); p.z += .16f * v * std::cos(v * 3.7f - tt * 1.3f + k * 2); put(p, tt, mix(j.core, f3(1, .75f, .62f), .35f) * ((1.15f - v) * 1.5f * (.6f + std::fabs(wv) * .9f)));
        } else {                                                  // tentacles: each point remembers where the rim was
          int n = 44, k = (int)(r.f() * n); float ph = (k + .5f) * 6.2831853f / n, len = 2.2f + 1.9f * hf(k * 3 + 11), v = r.f(), dl = v * 1.5f, td = tt - dl, qd = squeeze(beatPhase(td, j.per, j.off));
          f3 p = bell(1, ph, mixf(q, qd, satf(v * 5))); float w = v * len; p.y -= w + (q - qd) * .16f; float amp = .05f + .22f * v;
          p.x += amp * std::sin(w * 2.3f - tt * 2.4f + k * 1.7f) * .55f + amp * .7f * noise1(w * .9f - tt * .6f, k); p.z += amp * std::cos(w * 2.0f - tt * 2.1f + k * 2.3f) * .55f + amp * .7f * noise1(w * .9f - tt * .6f + 50, k);
          p.x *= 1 - .25f * v; p.z *= 1 - .25f * v; float sp = std::pow(satf(std::sin(v * 26 - tt * 6.2831853f / j.per + k * .3f) * .5f + .5f), 8.f);
          put(p, tt, mix(j.core, j.skin, satf(v * 1.2f)) * ((1 - v * .75f) * (.55f + 2.6f * sp)));
        }
      }
    });
  }
  // plankton: drifts, gathers into the word, lets go
  if (cut == 0) {
    float in = easeIO((t - .9f) / 1.7f), out = easeIO((t - 4.7f) / 1.5f); int n = QUAL > 1 ? 2400000 : 700000;
    parFor(64, [&](int b, int tid) { Rng r((uint64_t)FRAME * 31 + b * 7 + 99); for (int i = 0; i < n / 64; i++) {
      uint32_t id = r.u() % 60000; f3 h = wp[id] * .36f; float s1 = hf(id * 3), s2 = hf(id * 3 + 1), s3 = hf(id * 3 + 2), k = satf(in * 1.6f - s1 * .6f), o = satf(out * 1.5f - s2 * .5f), m = (1 - easeIO(k)) + easeIO(o);
      f3 w((s1 - .5f) * 3.6f + .3f * std::sin(t * .8f + s2 * 9), (s2 - .5f) * 2.0f + .2f * std::sin(t * .7f + s3 * 9) + .25f * t * .3f, (s3 - .5f) * 1.2f);
      float sx = .90f + h.x + (w.x) * m + .004f * std::sin(t * 3 + s3 * 40), sy = .02f + h.y + w.y * m + .004f * std::cos(t * 2.6f + s1 * 40), tw = .5f + .8f * hf(id * 7 + (int)(t * 6 + s1 * 6)); float bl = std::fabs(w.z) * m * .02f;
      S->px(tid, sx + r.g() * (.0009f + bl), sy + r.g() * (.0009f + bl), rgb(mix(f3(1.f, .84f, .66f), f3(.4f, .75f, 1.f), m * s3) * (tw * (1 - .55f * std::min(m, 1.f)) * 520.f / n))); } });
  }
  S->resolve(f, 11.5f);
  for (int i = 0; i < 260; i++) {                                 // marine snow
    f3 p((hf(i * 4) - .5f) * 7, std::fmod(hf(i * 4 + 1) * 5 - t * .05f + 10, 5.f) - 2.3f, hf(i * 4 + 2) * 6 - 3.0f); p.x += .1f * std::sin(t * .5f + i); float sx, sy, z; if (!cam.project(p, sx, sy, z) || z < .5f) continue;
    float R = std::fabs(1 - z / focus) * ap / (z * cam.fov) + .0012f; disc(f, sx, sy, R, f3(.35f, .62f, .8f) * (hf(i * 4 + 3) * 16.f / (1 + z * z * .3f)));
  }
  film.exposure = 1.05f; film.bloom = .22f; film.ca = .002f; film.vig = .5f;
}
