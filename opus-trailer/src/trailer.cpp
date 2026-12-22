// trailer.cpp - the edit. usage: trailer <width> <quality> <fps> <first> <last> [step]  -> raw rgb24 on stdout
#include "scenes.h"
#include "timeline.h"
int W = 1920, H = 1080, NT = 4, QUAL = 2, FRAME = 0; float FPS = 60;
void sceneEnd(Frame&, float t, Film&);
static void play(int s, Frame& f, float t, int cut, Film& m) {
  switch (s) { case 0: sceneTerrain(f, t, cut, m); break; case 1: sceneLight(f, t, cut, m); break; case 2: sceneGravity(f, t, cut, m); break; case 3: sceneInfinity(f, t, cut, m); break; case 4: sceneLife(f, t, cut, m); }
}
static void frameAt(float t, Frame& f, Film& m) {
  const float BAR = .2553f; f.bar = BAR;                                    // 2.39:1 until the title opens the frame
  auto kick = [&](float d, float a = .9f) { m.exposure *= 1 + a * std::exp(-d * 5.f); m.zoom *= 1 + .035f * std::exp(-d * 6.f); };
  auto shake = [&](float d, float a) { a *= std::exp(-d * 3.f); m.shx += noise1(t * 19, 4) * a; m.shy += noise1(t * 22, 5) * a; m.zoom *= 1 + a * 1.4f; };
  if (t < T_POINT) scenePrompt(f, t, m);
  else if (t < T_DROP) scenePoint(f, t - T_POINT, m);
  else if (t < T_LIGHT) { float d = t - T_DROP; sceneTerrain(f, d, 0, m); shake(d, .016f); m.exposure *= 1 + 5 * easeIn((d - 7.35f) / .65f, 2.5f); m.white = easeIn((d - 7.6f) / .4f, 2) * .85f; }
  else if (t < T_GRAV) { float d = t - T_LIGHT; sceneLight(f, d, 0, m); m.white = std::exp(-d * 11) * .85f; m.white = std::max(m.white, easeIn((d - 5.6f) / .4f, 2.5f)); }
  else if (t < T_INF) { float d = t - T_GRAV; sceneGravity(f, d, 0, m); m.white = std::exp(-d * 16); m.exposure *= 1 + 5 * std::exp(-d * 4.5f); shake(d, .012f); m.zoom *= 1 + .5f * easeIn((d - 7.4f) / .6f, 3); m.fade = 1 - .9f * easeIn((d - 7.6f) / .4f, 2); }
  else if (t < T_LIFE) { float d = t - T_INF; sceneInfinity(f, d, 0, m); kick(d, 1.6f); m.fade = 1 - easeIn((d - 5.4f) / .6f, 1.6f); }
  else if (t < T_MONT) { float d = t - T_LIFE; sceneLife(f, d, 0, m); m.fade = sstepf(0, .9f, d); m.exposure *= 1 + 1.2f * easeIn((d - 5) / 1.f, 2); }
  else if (t < T_STOP) { int i = 0; while (MONTAGE[i + 1].t <= t + 1e-4f) i++; const Shot& s = MONTAGE[i]; float d = t - s.t; play(s.scene, f, s.lt + d, s.cut, m); m.white = 0; kick(d, .8f); m.zoom *= 1 + .06f * d * 2; m.ca += .004f; m.exposure *= 1 + 1.2f * std::exp(-d * 18); m.white = easeIn((t - 59.8f) / .2f, 2) * .9f; }
  else if (t < T_TITLE) { float d = t - T_STOP; sceneSilence(f, d, m); m.white = std::exp(-d * 24) * .9f * (d < .25f); }
  else if (t < T_END) { float d = t - T_TITLE; f.bar = BAR * (1 - easeOut(d / .9f, 4)); sceneTitle(f, d, m); }
  else { f.bar = 0; sceneEnd(f, t - T_END, m); }
}
int main(int c, char** v) {
  W = atoi(v[1]); H = W * 9 / 16; H -= H & 1; QUAL = atoi(v[2]); FPS = atof(v[3]); int a = atoi(v[4]), b = atoi(v[5]), st = c > 6 ? atoi(v[6]) : 1; if (getenv("NT")) NT = atoi(getenv("NT"));
  Frame f; std::vector<uint8_t> o;
  for (FRAME = a; FRAME < b; FRAME += st) { f.clear(); Film m; frameAt(FRAME / FPS, f, m); develop(f, m, o); fwrite(o.data(), 1, o.size(), stdout); if (FRAME % 60 == 0) fprintf(stderr, "%d ", FRAME); }
}
