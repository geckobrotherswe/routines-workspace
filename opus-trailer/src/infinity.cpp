// infinity.cpp - an Apollonian sphere-inversion fractal, flown through at speed. Four lines define the whole cathedral.
#include "scenes.h"
struct Map { F d, t0, t1; };
static inline Map fr(V3 p, F s) {
  F sc(1.f), t0(1e3f), t1(1e3f);
  for (int i = 0; i < 8; i++) {
    p = V3(p.x - F(2.f) * vround(p.x * F(.5f)), p.y - F(2.f) * vround(p.y * F(.5f)), p.z - F(2.f) * vround(p.z * F(.5f)));
    F r2 = dot(p, p); t0 = vmin(t0, r2); t1 = vmin(t1, vabs(p.x)+vabs(p.z)*F(.2f));
    F k = s / vmax(r2, 1e-9f); p = p * k; sc *= k;
  }
  return {vabs(p.y) * F(.25f) / sc, t0, t1};
}
void sceneInfinity(Frame& f, float t, int cut, Film& film) {
  static TextTex word(layout("infinity", .06f), .032f);
  auto path = [&](float z) { return f3(1.0f + .16f * std::sin(z * .9f), .98f + .12f * std::sin(z * .63f + 1), z); };
  auto pos = [&](float t) { return cut == 0 ? .6f + .60f * t + .07f * t * t : cut == 1 ? 7.2f + t * 1.1f : 12.f + t * 1.4f; };
  auto camAt = [&](float t) {
    float z = pos(t); f3 o = path(z), a = path(z + .55f); a.y += .03f * std::sin(t);
    if (cut == 1) { a = path(z + .3f) + f3(.18f, .1f, 0); }
    return Cam::look(o, a, cut == 2 ? 1.15f : .85f, (cut ? .6f : 0) + .28f * std::sin(t * .55f + .3f) + (cut == 2 ? t : 0));
  };
  Cam c0 = camAt(t), c1 = camAt(t + .5f / FPS);
  float beat = std::fmod(t, .5f), pulse = std::exp(-beat * 5.f);
  F s(1.19f + .075f * std::sin(t * .75f + cut * 1.3f)); 
  f3 lp = path(pos(t) + 1.15f); lp.y += .10f;                          // a lantern flying ahead of us
  f3 wp = path(pos(cut ? -99.f : 4.6f)); Cam cw = camAt(3.4f);
  float wa = cut ? 0 : sstepf(.5f, 1.4f, t);
  float px = 2.f / H * c0.fov;
  rays(f, QUAL > 1 ? (H > 1440 ? 2 : 4) : 1, [&](F sx, F sy, F tm, F jit) {
    Ray r = camRay(c0, c1, tm, sx, sy); V3 col(F(0.f));
    F T(.012f), gl(0.f); M live = 0xFFFF; Map m{F(0.f), F(0.f), F(0.f)};
    for (int i = 0; i < 150 && live; i++) {
      Map q = fr(r.o + r.d * T, s); m.d = sel(live, q.d, m.d); m.t0 = sel(live, q.t0, m.t0); m.t1 = sel(live, q.t1, m.t1);
      F eps = F(.7f * px) * T + F(.00002f);
      live &= ~(q.d < eps); live &= T < F(14.f);
      T = sel(live, T + q.d * (i == 0 ? F(.6f) + jit * F(.4f) : F(.95f)), T);
    }
    M hit = T < F(14.f); V3 p = r.o + r.d * T; F e = vmax(F(.6f * px) * T, .00005f);
    V3 n(F(0.f)); const float K[4][3] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}};
    for (auto& k : K) { V3 kk((F(k[0])), F(k[1]), F(k[2])); n += kk * fr(p + kk * e, s).d; }
    n = normalize(n);
    F ao(0.f), w(1.f); for (int i = 1; i <= 5; i++) { F h = F(.011f * i * i); ao += w * vmax(h - fr(p + n * h, s).d * F(2.f), 0.f); w *= F(.62f); }
    ao = sat(F(1.f) - ao * F(9.f)); ao = ao * ao;
    V3 L = (V3)lp - p; F ld = length(L); L = L * (F(1.f) / ld);
    F sh(1.f), st = F(.004f) + jit * F(.004f);
    for (int i = 0; i < 22; i++) { F d = fr(p + n * (e * F(2.f)) + L * st, s).d; sh = vmin(sh, d * F(14.f) / st); st += clamp(d, .003f, .12f); st = vmin(st, ld); }
    sh = sat(sh);
    F dif = sat(dot(n, L)) * sh, at = F(1.f) / (F(.04f) + ld * ld * F(1.35f));
    V3 hv = normalize(L - r.d); F sp = vpow(sat(dot(n, hv)), 48.f) * sh, fre = vpow(sat(F(1.f) + dot(n, r.d)), 4.f);
    F a = sat(vpow(m.t0, .55f) * F(1.15f)), b = sat(m.t1 * F(2.2f));
    V3 alb = mix(V3(F(.50f), F(.10f), F(.035f)), V3(F(.80f), F(.52f), F(.33f)), a); alb = mix(V3(F(.02f), F(.11f), F(.16f)), alb, sat(b * F(1.3f)));
    V3 lit = alb * (V3(F(1.f), F(.60f), F(.32f)) * (dif * at * F(1.0f)));
    lit += V3(F(1.f), F(.75f), F(.5f)) * (sp * at * F(.9f));
    lit += alb * V3(F(.05f), F(.12f), F(.19f)) * (ao * (F(.55f) + F(.45f) * n.y) * F(1.1f));
    lit += V3(F(.10f), F(.22f), F(.32f)) * (fre * ao * F(.7f));
    F vein = vexp(-m.t0 * F(38.f)); lit += V3(F(1.f), F(.22f), F(.07f)) * (vein * F(1.0f + 9.f * pulse));   // creases glow on the beat
    F fog = F(1.f) - vexp(-T * T * F(.060f)); V3 fc(F(.006f), F(.020f), F(.032f));
    V3 c = sel(hit, mix(lit, fc, fog), fc);
    // in-scattered light around the lantern (analytic)
    V3 q = r.o - (V3)lp; F B = dot(r.d, q), C = dot(q, q), S = rsqrt(vmax(C - B * B, 1e-6f)), D = vmin(T, 14.f);
    F sc = S * (atan2v((D + B) * S, F(1.f)) - atan2v(B * S, F(1.f)));
    c += V3(F(1.f), F(.55f), F(.26f)) * (sc * F(.0045f + .006f * pulse)); 
    if (wa > 0) {                                                       // the word hangs in the nave; we fly through it
      F z = dot((V3)wp - r.o, (V3)cw.d) / vmax(dot(r.d, (V3)cw.d), 1e-3f); V3 h = r.o + r.d * z - (V3)wp;
      F k(1.f / .17f), dd = word.dist(dot(h, (V3)cw.r) * k, dot(h, (V3)cw.u) * k + F(.33f));
      M ok = (z > F(.01f)); F vis = sel(ok, sat(F(.5f) - dd / (z * F(px * 1.2f) * k)), F(0.f)) * F(wa) * sel(z < T, F(1.f), F(.16f));
      F hal = sel(ok, vexp(-vmax(dd, 0.f) * F(6.f)), F(0.f)) * F(wa * .05f);
      c = c * (F(1.f) - vis * F(.8f)) + V3(F(2.3f), F(1.95f), F(1.6f)) * vis + V3(F(1.f), F(.6f), F(.35f)) * hal;
    }
    return c;
  });
  film.exposure = 1.25f; film.bloom = .13f; film.ca = .003f; film.streak = .03f;
}
