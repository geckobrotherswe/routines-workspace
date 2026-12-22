// gravity.cpp - a Schwarzschild black hole. Every ray is a photon geodesic: a = -3/2 h^2 r / |r|^5
#include "scenes.h"
static V3 heat(F t) {  // hot gas ramp: ember -> clay -> gold -> white-blue
  V3 c = mix(V3(F(.55f), F(.05f), F(.012f)), V3(F(1.f), F(.30f), F(.07f)), sat(t * F(2.2f)));
  c = mix(c, V3(F(1.f), F(.68f), F(.36f)), sat((t - F(.42f)) * F(2.4f)));
  return mix(c, V3(F(.86f), F(.92f), F(1.1f)), sat((t - F(.85f)) * F(1.5f)));
}
static V3 sky(V3 d, float px) {
  V3 col(F(0.f));
  for (int k = 0; k < 2; k++) {                       // stars on a cube-ish lattice of directions
    F s(k ? 95.f : 46.f); V3 q = d * s, c(vfloor(q.x), vfloor(q.y), vfloor(q.z));
    I h = ihash(lat(toI(c.x), toI(c.y), toI(c.z)) + I(k * 991)), h2 = ihash(h + I(17));
    V3 o = q - c - V3(h01(h) * F(.6f) + F(.2f), h01(h2) * F(.6f) + F(.2f), h01(ihash(h2 + I(5))) * F(.6f) + F(.2f));
    F e = h01(ihash(h2 + I(31))), b = vexp(-dot(o, o) * F(k ? 70.f : 160.f)) * vpow(e, 14.f) * F(k ? 5.f : 14.f);
    F w = h01(ihash(h2 + I(77)));
    col += V3(b * (F(.75f) + w * F(.35f)), b * F(.86f), b * (F(1.15f) - w * F(.4f)));
  }
  F n = fbm(d * F(2.3f) + V3(F(4.f)), 5), m = fbm(d * F(5.f) + V3(F(9.f)), 4);
  F band = vexp(-(d.y - d.x * F(.35f) - F(.05f)) * (d.y - d.x * F(.35f) - F(.05f)) * F(7.f));
  F g = vpow(sat(n * F(1.5f) - F(.35f)), 2.f) * (F(.25f) + band);
  col += V3(g * F(.045f) + m * g * F(.07f), g * F(.06f), g * F(.11f));
  return col;
}
void sceneGravity(Frame& f, float t, int cut, Film& film) {
  static TextTex word(layout("gravity", .06f), .030f);
  float px = 2.f / H;
  auto camAt = [&](float t) {
    if (cut == 1) { float a = 2.2f + t * .5f; return Cam::look(f3(std::cos(a) * 6.8f, .55f + t * .2f, std::sin(a) * 6.8f), f3(0, 0, 0) + f3(-std::sin(a), 0, std::cos(a)) * 2.2f, .62f, .25f); }
    if (cut == 2) { float a = -.6f - t * .3f, d = 13 - t * 6; return Cam::look(f3(std::cos(a) * d * .5f, d * .86f, std::sin(a) * d * .5f), f3(0), .55f, t * .8f); }
    float k = easeIO(t / 8.4f), a = -1.95f + .62f * k, d = mixf(7.5f, 21.f, easeOut(t / 8.f, 2.2f));
    float el = mixf(.05f, .135f, k);
    f3 o(std::cos(a) * d * std::cos(el), std::sin(el) * d, std::sin(a) * d * std::cos(el)), side = normalize(cross(f3(0, 1, 0), f3(0) - o));
    float off = mixf(4.6f, 0.f, easeOut(t / 5.f, 2.5f));
    return Cam::look(o, side * off + f3(0, -.5f * easeOut(t / 5.f), 0), .50f, mixf(-.24f, -.10f, k));
  };
  Cam c0 = camAt(t), c1 = camAt(t + .5f / FPS), cw = c0;
  float slide = easeIO((t - 3.4f) / 5.2f), wu = mixf(.95f, -.10f, slide) - .02f * t, ww = mixf(-.17f, .03f, slide);  // word drifts behind the hole
  float wa = cut ? 0 : sstepf(2.5f, 3.6f, t);
  F time(t * 2.6f + 34.f);
  rays(f, QUAL > 1 ? (H > 1440 ? 2 : 4) : 1, [&](F sx, F sy, F tm, F jit) {
    Ray r = camRay(c0, c1, tm, sx, sy); V3 p = r.o, v = r.d;
    F b = dot(p, v), R2(15.5f * 15.5f), disc_ = b * b - dot(p, p) + R2;   // skip empty space up to r = 15.5
    M miss = disc_ < F(0.f); F adv = sel(dot(p, p) > R2, -b - vsqrt(disc_), F(0.f));
    p = p + v * vmax(sel(miss, F(0.f), adv), 0.f);
    V3 hv = cross(p, v); F h2 = dot(hv, hv);
    V3 col(F(0.f)); F tr(1.f); M live = (M)~miss, hole = 0;
    for (int i = 0; i < 260 && live; i++) {
      F r2 = dot(p, p), rr = vsqrt(r2);
      hole |= live & (rr < F(1.01f)); live &= ~(rr < F(1.01f)); live &= ~((r2 > R2 * F(1.02f)) & (dot(p, v) > F(0.f)));
      live &= tr > F(.01f);
      if (!live) break;
      F dt = clamp((rr - F(.9f)) * F(.13f), .025f, .8f);
      F hh = F(.022f) + rr * F(.0085f), ay = vabs(p.y);
      M band = (rr > F(2.1f)) & (rr < F(13.f));
      dt = sel(band, vmin(dt, vmax(ay * F(.45f), hh * F(.55f))), dt);
      if (i == 0) dt = dt * jit;
      M in = live & band & (ay < hh * F(2.6f));
      if (in) {
        F ir = rsqrt(r2), om = F(1.f) * ir * vsqrt(ir), ang = om * time, sa = vsin(ang), ca = vcos(ang);
        F nx = p.x * ir, nz = p.z * ir, cx = nx * ca - nz * sa, cz = nx * sa + nz * ca;
        F n1 = fbm(V3(rr * F(2.1f), cx * F(1.7f), cz * F(1.7f)), 3), n2 = fbm(V3(rr * F(13.f), cx * F(6.f), cz * F(6.f)), 4);
        F tex = vpow(sat(n1 * F(1.35f) + n2 * F(1.15f) - F(.52f)), 2.6f) * F(4.2f) + F(.05f);
        F prof = sstep(2.5f, 3.3f, rr) * sstep(13.f, 5.5f, rr);
        F yy = p.y / hh, den = vexp(-yy * yy * F(1.4f)) * prof * tex;
        F be = vmin(rsqrt(F(2.f) * (rr - F(1.f))), .8f);            // orbital speed / c
        F mu = (p.z * v.x - p.x * v.z) * ir;                       // motion toward the camera
        F g = vsqrt((F(1.f) - ir) * (F(1.f) - be * be)) / (F(1.f) - be * mu);
        F T = vpow(F(3.f) * ir, .85f) * g * F(1.12f);
        F e = den * vpow(g, 3.2f) * vpow(F(3.f) * ir, 2.f) * F(24.f) * dt;
        F al = F(1.f) - vexp(-den * dt * F(3.0f));
        V3 q = heat(T);
        e = sel(in, e, F(0.f)); al = sel(in, al, F(0.f));
        col += q * (e * tr); tr *= F(1.f) - al;
      }
      F r5 = r2 * r2 * rr, k = F(-1.5f) * h2 / r5 * dt;
      V3 v2 = v + p * k, p2 = p + v2 * dt;
      p = sel(live, p2, p); v = sel(live, v2, v);
    }
    v = normalize(v);
    F vis = sel(hole | live, F(0.f), tr);
    V3 s = sky(v, px);
    if (wa > 0) {                                                  // the word lives at infinity, so its light bends too
      F z = dot(v, cw.d), u = dot(v, cw.r) / z / F(cw.fov), w = dot(v, cw.u) / z / F(cw.fov);
      F sc(1.f / .215f), dd = word.dist((u - F(wu)) * sc, (w - F(ww)) * sc + F(.33f));
      F a = sel(z > F(.1f), sat(F(.5f) - dd * F(.215f / px * .8f)), F(0.f)) * F(wa);
      s += V3(a * F(2.1f), a * F(1.75f), a * F(1.45f)) + V3(F(.10f), F(.05f), F(.03f)) * (vexp(-vmax(dd, 0.f) * F(7.f)) * F(wa) * sel(z > F(.1f), F(1.f), F(0.f)));
    }
    return col + s * vis;
  });
  film.exposure = .95f; film.bloom = .16f; film.streak = .05f; film.ca = .002f;
}
