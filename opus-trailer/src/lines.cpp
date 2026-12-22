// lines.cpp - a point becomes a string, a string becomes a score, a score becomes a landscape.
#include "terrain.h"
#include "timeline.h"
static void say(Frame& f, const char* s, float t, float a, float b, float y, float sz, f3 c) {
  if (t < a || t > b + .7f) return; Text T = layout(s, .05f);
  drawText(f, T, 0, y, sz, .030f, c, [&](int i) { GA g; float d = t - a - i * .028f, o = 1 - satf((t - b) / .5f); g.a = sstepf(0, .6f, d) * o * o; g.blur = .32f * (1 - easeOut(d / .75f)) + .2f * (1 - o); g.dx = (i - T.size() * .5f) * .018f * (t - a); return g; });
}
void scenePoint(Frame& f, float t, Film& film) {
  static std::unique_ptr<Splat> S; if (!S) S.reset(new Splat); S->clear();
  float beat = std::exp(-std::fmod(t, 2.f) * 3.2f), b2 = std::exp(-std::fmod(t, .5f) * 6.f), hit = std::exp(-t * 2.2f);
  float grow = easeIO((t - 3.7f) / 1.1f), field = easeIO((t - 7.9f) / 1.2f), pt = 1 - grow;
  float P = (.8f + 1.3f * beat + 7 * hit) * (1 - .85f * grow);
  if (pt > 0) { disc(f, 0, 0, .0052f, f3(1.f, .62f, .40f) * (P * 1.9f * pt)); glow(f, 0, 0, .014f + .012f * beat + .05f * hit, CLAY * (P * .62f * pt)); }
  if (t < 9) for (int i = 0; i < 900; i++) {                      // dust in the light of the point
    Cam cam = Cam::look(f3(std::sin(t * .11f) * .5f, .1f, -2.6f + t * .10f), f3(0), .5f); f3 p((hf(i * 5) - .5f) * 4.6f, (hf(i * 5 + 1) - .5f) * 2.4f, (hf(i * 5 + 2) - .5f) * 4.2f);
    p = p + f3(noise1(t * .22f + i, 1), noise1(t * .2f + i, 2), noise1(t * .21f + i, 3)) * .14f; float push = 1 + .22f * easeOut(t / 1.5f); p = p * push; float sx, sy, z; if (!cam.project(p, sx, sy, z) || z < .3f) continue;
    float ly = std::fabs(p.x) > 1.6f * grow ? std::fabs(p.x) - 1.6f * grow : 0, d2 = p.y * p.y + p.z * p.z + ly * ly, R = std::fabs(1 - z / 2.6f) * .030f / (z * .5f) + .0016f;
    disc(f, sx, sy, R, mix(IVORY, CLAY, hf(i * 5 + 3)) * ((.35f + .9f * P * pt + .8f * grow) * 1.5f / (.05f + d2) * (1 - field) * satf(t * 2) * (.3f + hf(i * 5 + 4))));
  }
  // the string: photographed with a slow shutter, so vibration becomes a volume
  FlyCam c = terrainCam(t - 12, 0);
  float amp = terrainH(0, 0) * 0 + easeIn((t - 9.7f) / 2.3f, 2.4f), joy = sstepf(8.1f, 9.4f, t) * (1 - .75f * easeIO((t - 10.3f) / 1.6f)), tm = t;
  auto disp = [&](float x, float z) { float q = std::exp(-x * x * .55f), n = noise1(x * 2.3f + z * 7.7f, 5) + .6f * noise1(x * 5.1f - tm * 1.3f + z * 3.1f, 6) + .35f * noise1(x * 11.f + tm * 2.1f + z * 5, 7); return joy * q * satf((z - c.o.z - .3f) * .30f) * (.16f * std::fabs(n) + .02f) * (.6f + .7f * b2); };
  float zs = std::ceil((c.o.z + .55f) / LINE_DZ) * LINE_DZ;
  if (grow > 0 && field < 1) {
    float L = 1.95f * grow; int n = QUAL > 1 ? 2600000 : 700000;
    parFor(64, [&](int b, int tid) { Rng r((uint64_t)FRAME * 13 + b * 5); for (int i = 0; i < n / 64; i++) {
      float x = (r.f() * 2 - 1) * L, tt = t - r.f() * .085f, y = 0; float u = (x / 1.95f + 1) * .5f; int strand = r.u() % 3;
      for (int k = 0; k < 8; k++) { float t0 = 4 + k * .5f, d = tt - t0; if (d < 0) break; if (d > 2.4f) continue; int m = 2 + (k * 2 + strand) % 7; y += std::sin(u * 3.14159f * m) * std::cos(d * (17 + m * 5.3f) + strand * 1.4f) * std::exp(-d * 1.9f) * (.27f - m * .018f) * satf(d * 20); }
      float slice = (terrainH(c.o.x + x * c.fov * (zs - c.o.z), zs) * amp + disp(c.o.x + x * c.fov * (zs - c.o.z), zs) - c.o.y) / ((zs - c.o.z) * c.fov) + c.shift; y = mixf(y, slice, field);
      float e = satf((L - std::fabs(x)) * 12) ; S->px(tid, x, y + r.g() * .0010f, rgb(mix(IVORY, CLAY * 1.3f, .25f + .33f * strand) * (e * (1 - field * .6f)))); } });
    S->resolve(f, 1500.f / n * 5.0f * (1 + b2 * .6f));
  }
  if (t > 7.9f) {
    LineCfg l; l.o = c.o; l.fov = c.fov; l.shift = c.shift; l.amp = amp; l.disp = disp; float reach = c.o.z + .5f + 26 * easeIn((t - 7.9f) / 2.6f, 2.2f), up = easeIn((t - 10) / 2.f, 2);
    l.bright = (.95f + .30f * b2 + .5f * up); l.col = mix(IVORY, f3(1.f, .74f, .52f), .5f); l.weight = [&](float z) { float s = std::exp(-std::fabs(std::fmod(t, 1.f) * 16 - (z - c.o.z)) * .8f); return satf((reach - z) * 1.2f) * (1 + 1.5f * s * up); };
    drawLines(f, l);
  }
  say(f, "i have no camera.", t, 1.2f, 3.4f, -.40f, .098f, IVORY * .95f); say(f, "no orchestra.", t, 5.0f, 7.4f, -.46f, .098f, IVORY * .95f); say(f, "so i wrote them.", t, 8.5f, 11.45f, .43f, .115f, mix(IVORY, f3(1, .8f, .6f), .3f) * 1.25f);
  film.bloom = .18f; film.streak = .035f + .05f * hit; film.zoom = 1 + .02f * beat * (t < 8) + .10f * easeIn((t - 11) / 1.f, 3); film.exposure = 1 + 1.2f * hit;
}
