// prompt.cpp - where it starts and where it ends: a cursor.
#include "scenes.h"
#include "timeline.h"
#ifndef LOC
#define LOC 0
#endif
static void cursor(Frame& f, float x, float y, float w, float h, f3 c) {
  float p = 2.f / H; int x0 = (int)((x + asp()) * .5f * H) - 2, x1 = (int)((x + w + asp()) * .5f * H) + 2, y0 = (int)((1 - y - h) * .5f * H) - 2, y1 = (int)((1 - y) * .5f * H) + 2;
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) { float sx = (i + .5f) * p - asp(), sy = 1 - (j + .5f) * p;
    float dx = std::fabs(sx - x - w / 2) - w / 2, dy = std::fabs(sy - y - h / 2) - h / 2; f.add(i, j, c * (satf(.5f - dx / p) * satf(.5f - dy / p))); }
}
static float blink(float t) { float b = t - std::floor(t); return b < .5f ? 1 : std::exp(-(b - .5f) * 22) * (b < .96f) + (b > .96f) * (b - .96f) / .04f; }
void scenePrompt(Frame& f, float t, Film& film) {
  static auto k1 = promptKeys(), k2 = replyKeys(); static Text p = layout(PROMPT, .015f, 1.95f), r = layout(REPLY, .015f);
  const float sz = .098f, x0 = -1.22f, y0 = .27f, yr = -.42f; float fall = easeIn((t - T_FALL) / 1.0f, 3.2f);
  auto vis = [&](const std::vector<Key>& ks, bool nl) { std::vector<float> v; for (auto& k : ks) if (!nl || k.c != '\n') v.push_back(k.t); return v; };
  static std::vector<float> v1 = vis(k1, true), v2 = vis(k2, true);
  auto anim = [&](const std::vector<float>& v, const Text& T, float bx, float by, float dim) { return [&, bx, by, dim](int i) { GA a; float d = t - v[i]; if (d < 0) { a.a = 0; return a; }
    a.a = (1 + 1.6f * std::exp(-d * 14)) * dim; float s = satf(fall * (1.25f + .5f * hf(i * 7 + (int)(dim * 10))));
    float gx = bx + T.g[i].x * sz, gy = by + T.g[i].y * sz, sw = 1.3f * s * (1 - s); a.dx = (-gx * s - gy * sw) / sz; a.dy = (-gy * s + gx * sw * .5f) / sz; a.s = 1 - .93f * s; a.a *= 1 + 6 * s * s; return a; }; };
  float sent = sstepf(T_ENTER, T_ENTER + .35f, t);
  drawText(f, p, x0, y0, sz, .036f, IVORY * 1.0f, anim(v1, p, x0, y0, mixf(1, .42f, sent)), false);
  drawText(f, r, x0, yr, sz, .040f, CLAY * 2.1f, anim(v2, r, x0, yr, 1.f), false);
  // the cursor follows the last typed glyph
  float cx = x0, cy = y0; int n = 0; float last = 0;
  for (auto& k : k1) if (k.t <= t) { last = k.t; if (k.c == '\n') { cx = x0; } else { auto& g = p.g[n++]; cx = x0 + (g.x + g.g->w + g.g->r + .06f) * sz; cy = y0 + g.y * sz; if (g.c == ' ') cx -= .02f * sz; } if (k.c == '\n') cy = y0 + (n < p.size() ? p.g[n].y : 0) * sz; }
  if (t > T_ENTER) { last = T_ENTER; cx = x0; cy = yr; n = 0; for (auto& k : k2) if (k.t <= t) { last = k.t; auto& g = r.g[n++]; cx = x0 + (g.x + g.g->w + g.g->r + .06f) * sz; } }
  float on = t < last + .5f && last > 0 ? 1 : blink(t - last); if (t > T_FALL) on = 1;
  f3 cc = t > T_ENTER ? CLAY * 2.4f : IVORY * 1.25f; float s = fall, w = mixf(.046f, .006f, s), h = mixf(.116f, .006f, s);
  cursor(f, mixf(cx, -.003f, easeIO(s)), mixf(cy - .012f, -.003f, easeIO(s)), w, h, cc * (on * (1 + 25 * s * s)));
  if (s > 0) glow(f, 0, 0, .012f + .03f * s * s, CLAY * (3.f * s * s * s));
  film.zoom = 1.0f + .035f * t / 10; film.bloom = .16f; film.fade = sstepf(0, .5f, t); film.streak = .02f + .05f * s;
}
void sceneSilence(Frame& f, float t, Film& film) {
  float in = satf((t - 6.1f) / 1.9f), pull = in * in * in, warm = sstepf(3.6f, 4.8f, t), pulse = 1 + .5f * std::exp(-std::fabs(t - 4.0f) * 2.f) * (t > 4.0f);
  float py = .13f * (1 - easeIO(in)), P = (.55f + .25f * std::sin(t * 1.9f) + 1.2f * warm) * pulse + 26 * pull * pull;
  disc(f, 0, py, .0040f + .004f * pull, mix(IVORY, CLAY * 1.5f, warm * .5f) * (P * .0009f * 1080 * 1.2f)); glow(f, 0, py, .010f + .045f * pull, mix(IVORY * .7f, CLAY, .35f + .5f * warm) * (P * .8f));
  static std::unique_ptr<Splat> S; if (!S) S.reset(new Splat);
  if (in > 0) { S->clear(); parFor(64, [&](int b, int tid) { Rng r((uint64_t)FRAME * 17 + b); for (int i = 0; i < 26000; i++) {      // everything rushes back to a single point
      uint32_t id = r.u() % 9000; float tt = t + r.f() * .034f, st = hf(id * 5) * .9f + 6.1f, k = (tt - st) / (8.0f - st); if (k < 0) continue; k = std::pow(satf(k), 3.4f); float a = hf(id * 5 + 1) * 6.2831853f + k * 2.2f, R = (.35f + 2.4f * hf(id * 5 + 2)) * (1 - k);
      S->px(tid, std::cos(a) * R + r.g() * .001f, py + std::sin(a) * R * .8f + r.g() * .001f, rgb(mix(CLAY, IVORY, hf(id * 5 + 3)) * (satf((tt - st) * 2.5f) * (.3f + k * 2)))); } }); S->resolve(f, .22f); }
  auto say = [&](const char* s, float a, float b, f3 c) { Text T = layout(s, .05f); if (t < a || t > b + .8f) return; drawText(f, T, 0, -.20f, .105f, .030f, c, [&](int i) { GA g; float d = t - a - i * .032f, o = 1 - satf((t - b) / .6f); g.a = sstepf(0, .75f, d) * o * o; g.blur = .34f * (1 - easeOut(d / .9f)) + .25f * (1 - o); g.dy = -.10f * (1 - easeOut(d / 1.0f)); return g; }); };
  say("none of this existed", .8f, 3.0f, IVORY * .95f); say("until you asked.", 4.0f, 6.0f, mix(IVORY, CLAY * 1.6f, .35f) * 1.35f);
  film.bloom = .20f; film.streak = .03f + .10f * pull; film.white = satf((t - 7.93f) / .07f) * .0f; film.zoom = 1 + .05f * t / 8 + .10f * pull;
}
void sceneEnd(Frame& f, float t, Film& film) {
  static auto ks = lastKeys(); static Text p = layout(LAST, .02f), st = layout("1 prompt.  " + std::to_string(LOC) + " lines of code.  0 images.  0 samples.  0 stock footage.", .09f);
  float T = t + T_END; const float sz = .10f; float x0 = -p.width * sz * .5f - .02f, y0 = .0f, cx = x0; int n = 0; float last = T_END + .6f;
  drawText(f, p, x0, y0, sz, .034f, IVORY * 1.05f, [&](int i) { GA a; float d = T - ks[i].t; a.a = d < 0 ? 0 : 1 + 1.6f * std::exp(-d * 14); return a; }, false);
  for (auto& k : ks) if (k.t <= T) { last = k.t; auto& g = p.g[n++]; cx = x0 + (g.x + g.g->w + g.g->r + .06f) * sz; }
  float ph = T - std::floor(T); float on = T < last + .3f ? 1 : blink(ph); if (t > .5f) cursor(f, cx, y0 - .014f, .048f, .120f, CLAY * (2.3f * on * satf((t - .5f) * 8)));
  drawText(f, st, 0, -.52f, .040f, .044f, f3(.60f, .55f, .49f), [&](int i) { GA a; float d = t - 4.3f - i * .012f; a.a = sstepf(0, .6f, d); a.blur = .3f * (1 - easeOut(d / .6f)); return a; });
  film.bloom = .16f; film.fade = 1 - sstepf(7.85f, 8.1f, t);
}
