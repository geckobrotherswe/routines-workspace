// terrain.cpp - ridged noise, carved by a few million virtual raindrops, lit by a rising sun through real shadowed fog.
#include "terrain.h"
static const int N = 2048; static const float X0 = -16, Z0 = -4, SZ = 32, CELL = SZ / N;
static std::vector<float> Hm, Ao, Sh;

static float fb(float x, float y, int o, uint32_t s) {   // scalar 2D value fbm (ridged if o<0)
  bool r = o < 0; o = std::abs(o); float a = .5f, v = 0, w = 1;
  for (int i = 0; i < o; i++) {
    float fx = std::floor(x), fy = std::floor(y), u = x - fx, q = y - fy; u = u * u * u * (u * (u * 6 - 15) + 10); q = q * q * q * (q * (q * 6 - 15) + 10);
    auto h = [&](int a, int b) { return hf((uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (s + i * 101)); };
    int X = (int)fx, Y = (int)fy; float n = mixf(mixf(h(X, Y), h(X + 1, Y), u), mixf(h(X, Y + 1), h(X + 1, Y + 1), u), q);
    if (r) { n = 1 - std::fabs(2 * n - 1); n *= n; v += a * n * w; w = satf(n * 1.6f); } else v += a * n;
    float tx = x * 1.62f - y * 1.18f + 3.1f; y = x * 1.18f + y * 1.62f + 7.7f; x = tx; a *= .5f;
  }
  return v;
}
static float meander(float z) { return .7f * std::sin(z * .33f + .6f) + .25f * std::sin(z * .9f); }
static void build() {
  if (!Hm.empty()) return;
  const char* cache = getenv("TERRAIN_CACHE");            // optional: skip the erosion when testing
  if (cache) if (FILE* f = fopen(cache, "rb")) {
    Hm.resize((size_t)N * N); Ao.resize(Hm.size()); Sh.resize(Hm.size());
    size_t n = fread(Hm.data(), 4, Hm.size(), f) + fread(Ao.data(), 4, Ao.size(), f); fclose(f); if (n == Hm.size() * 2) return;
  }
  Hm.resize((size_t)N * N); Ao.resize(Hm.size()); Sh.resize(Hm.size());
  parFor(N, [&](int j, int) { for (int i = 0; i < N; i++) {
    float x = X0 + i * CELL, z = Z0 + j * CELL;
    float wx = x + 1.1f * (fb(x * .3f, z * .3f, 4, 5) - .5f), wz = z + 1.1f * (fb(x * .3f + 9, z * .3f, 4, 6) - .5f);
    float r = fb(wx * .24f + 40, wz * .24f, -7, 11), m = fb(x * .5f, z * .5f, 5, 31);
    float dv = std::fabs(x - meander(z)), wall = sstepf(1.0f, 8.5f, dv), floor_ = sstepf(.75f, 2.6f, dv);
    float h = -.12f + floor_ * .12f + wall * (r * 3.7f + .4f) + floor_ * m * .28f;
    float px = x + 1.7f, pz = z - 17.5f, pr = std::sqrt(px * px * 1.1f + pz * pz * .8f);      // the hero massif
    h += std::exp(-pr * .40f) * (3.9f + 3.0f * r) * sstepf(8, 13, z);
    float qx = x - 4.8f, qz = z - 12, qr = std::sqrt(qx * qx + qz * qz); h += std::exp(-qr * .75f) * (.5f + 1.2f * r);
    h *= sstepf(-7.f, 6.f, z) * .55f + .45f;
    Hm[(size_t)j * N + i] = h;
  } });
  // hydraulic erosion: droplets run downhill, carry sediment, cut gullies, drop it where they slow
  int drops = 1800000; parFor(64, [&](int b, int) {
    Rng g(b * 7717 + 3);
    for (int k = 0; k < drops / 64; k++) {
      float x = g.f() * (N - 4) + 1, y = g.f() * (N - 4) + 1, dx = 0, dy = 0, v = 1, w = 1, s = 0;
      for (int st = 0; st < 90; st++) {
        int xi = (int)x, yi = (int)y; float u = x - xi, q = y - yi; float* p = &Hm[(size_t)yi * N + xi];
        float a = p[0], bb = p[1], c = p[N], d = p[N + 1], h = mixf(mixf(a, bb, u), mixf(c, d, u), q);
        float gx = mixf(bb - a, d - c, q), gy = mixf(c - a, d - bb, u);
        dx = dx * .12f - gx * .88f; dy = dy * .12f - gy * .88f; float l = std::sqrt(dx * dx + dy * dy); if (l < 1e-8f) break; dx /= l; dy /= l;
        x += dx; y += dy; if (x < 1 || y < 1 || x >= N - 2 || y >= N - 2) break;
        int x2 = (int)x, y2 = (int)y; float u2 = x - x2, q2 = y - y2; float* p2 = &Hm[(size_t)y2 * N + x2];
        float h2 = mixf(mixf(p2[0], p2[1], u2), mixf(p2[N], p2[N + 1], u2), q2), dh = (h2 - h) / CELL;
        if (h2 < -.03f) break;
        float cap = std::max(-dh, .02f) * v * w * 2.6f, amt;
        if (dh > 0 || s > cap) amt = dh > 0 ? std::min(dh, s) : (s - cap) * .25f; else amt = -std::min((cap - s) * .30f, -dh * .6f);
        s -= amt; float e = amt * CELL * .55f;
        p[0] += e * (1 - u) * (1 - q); p[1] += e * u * (1 - q); p[N] += e * (1 - u) * q; p[N + 1] += e * u * q;
        v = std::sqrt(std::max(.05f, v * v - dh * .5f)); v = std::min(v, 4.f); w *= .975f;
      }
    }
  });
  // openness (cheap AO): height against a wide blur
  std::vector<float> a = Hm, b(a.size());
  for (int pass = 0; pass < 4; pass++) { int R = pass < 2 ? 10 : 26;
    if (pass == 2) for (size_t i = 0; i < a.size(); i++) { Ao[i] = Hm[i] - a[i]; }
    parFor(N, [&](int j, int) { float s = 0; for (int i = -R; i < N; i++) { s += a[(size_t)j * N + std::min(i + R, N - 1)]; if (i - R - 1 >= 0) s -= a[(size_t)j * N + i - R - 1]; else if (i > 0 || i - R - 1 < -R) {} if (i >= 0) b[(size_t)j * N + i] = s / (std::min(i + R, N - 1) - std::max(i - R, 0) + 1 + (i + R >= N ? i + R - N + 1 : 0)); } });
    parFor(N, [&](int i, int) { float s = 0; for (int j = -R; j < N; j++) { s += b[(size_t)std::min(j + R, N - 1) * N + i]; if (j - R - 1 >= 0) s -= b[(size_t)(j - R - 1) * N + i]; if (j >= 0) a[(size_t)j * N + i] = s / (std::min(j + R, N - 1) - std::max(j - R, 0) + 1 + (j + R >= N ? j + R - N + 1 : 0)); } });
  }
  for (size_t i = 0; i < a.size(); i++) Ao[i] = clampf(.62f + Ao[i] * 3.2f + (Hm[i] - a[i]) * 1.0f, .12f, 1.f);
  if (cache) if (FILE* f = fopen(cache, "wb")) { fwrite(Hm.data(), 4, Hm.size(), f); fwrite(Ao.data(), 4, Ao.size(), f); fclose(f); }
}
float terrainH(float x, float z) {
  build(); float X = clampf((x - X0) / CELL, 0, N - 1.01f), Y = clampf((z - Z0) / CELL, 0, N - 1.01f); int a = (int)X, b = (int)Y; float u = X - a, q = Y - b;
  const float* p = &Hm[(size_t)b * N + a]; return std::max(0.f, mixf(mixf(p[0], p[1], u), mixf(p[N], p[N + 1], u), q));
}
static inline F tex(const std::vector<float>& T, F x, F z) {
  F X = clamp((x - F(X0)) * F(1 / CELL), 0.f, N - 1.01f), Y = clamp((z - F(Z0)) * F(1 / CELL), 0.f, N - 1.01f), a = vfloor(X), b = vfloor(Y), u = X - a, q = Y - b;
  I i = toI(b) * I(N) + toI(a); const float* p = T.data();
  return mix(mix(gather(p, i), gather(p, i + I(1)), u), mix(gather(p, i + I(N)), gather(p, i + I(N + 1)), u), q);
}
static void shadowSweep(f3 s) {    // height of the shadow volume over every point, one pass away from the sun
  float ox = s.x / s.z, l = std::sqrt(1 + ox * ox) * CELL, drop = s.y / std::sqrt(s.x * s.x + s.z * s.z) * l;
  int k = (int)std::floor(ox); float f = ox - k;
  std::copy(&Hm[(size_t)(N - 1) * N], &Hm[(size_t)(N - 1) * N] + N, &Sh[(size_t)(N - 1) * N]);
  for (int j = N - 2; j >= 0; j--) { const float* p = &Sh[(size_t)(j + 1) * N], *h = &Hm[(size_t)j * N]; float* o = &Sh[(size_t)j * N];
    int e = N - 2 - k; for (int i = 0; i < e; i++) { float v = p[i + k] * (1 - f) + p[i + k + 1] * f - drop; o[i] = v > h[i] ? v : h[i]; }
    for (int i = std::max(e, 0); i < N; i++) o[i] = h[i]; }
}
static F march(V3 o, V3 d, F t, F tmax, int steps, float px, M live) {
  F prev = t; M hit = 0;
  for (int i = 0; i < steps && live; i++) {
    V3 p = o + d * t; F g = p.y - tex(Hm, p.x, p.z);
    M h = live & (g < t * F(px * .5f)); hit |= h; live &= ~h;
    live &= t < tmax; live &= ~((p.y > F(11.f)) & (d.y > F(0.f)));
    prev = sel(live, t, prev); t = sel(live, t + vmax(g * F(.30f), t * F(.0030f) + F(.002f)), t);
  }
  F a = prev, b = t;
  for (int i = 0; i < 6; i++) { F m = (a + b) * F(.5f); V3 p = o + d * m; M in = p.y < tex(Hm, p.x, p.z); b = sel(in, m, b); a = sel(in, a, m); }
  return sel(hit, b, F(1e4f));
}
FlyCam terrainCam(float t, int cut) {
  if (cut == 1) return {f3(1.6f - t * .5f, 1.9f + t * .1f, 3.f + t * 1.2f), .42f, .0f};
  if (cut == 2) return {f3(-.2f, .10f, 5.f + t * 2.4f), .62f, .16f};
  float k = std::max(t, 0.f); float z = -2.6f + .10f * (t + 12) * (t < 0) + (t >= 0 ? 1.2f + .62f * k + .8f * (1 - std::exp(-k * 1.4f)) : 0.f);
  return {f3(meander(z + 1.2f) * .45f, .40f + .050f * k + .16f * sstepf(0, 7, k), z), .50f, -.17f};
}
void drawLines(Frame& f, const LineCfg& c) {
  build();
  int k0 = (int)std::ceil((c.o.z + .35f) / LINE_DZ), k1 = (int)((c.o.z + c.zmax) / LINE_DZ);
  std::vector<std::vector<float>> cols(1);
  parFor(W / 8 + 1, [&](int b, int) {
    for (int x = b * 8; x < std::min(W, b * 8 + 8); x++) {
      float sx = (x + .5f) * 2 / H - asp(), dx = 2.f / H, hor = 1e9f;    // hor: highest covered pixel row (y down)
      for (int k = k0; k <= k1; k++) {
        float z = k * LINE_DZ, d = (z - c.o.z), wt = c.weight(z); if (wt < -.5f) continue;
        auto Y = [&](float s) { float wx = c.o.x + s * c.fov * d; float h = terrainH(wx, z) * c.amp + (c.disp ? c.disp(wx, z) : 0.f); return (1 - ((h - c.o.y) / (d * c.fov) + c.shift)) * .5f * H; };
        float y = Y(sx), y2 = Y(sx + dx), sl = std::sqrt(1 + (y2 - y) * (y2 - y)); if (y > hor + 2.5f * sl) continue;
        float r = 1.25f * H / 1080.f * (1 + .9f / (1 + d * d)), br = wt * c.bright * std::exp(-d * .055f);
        float ex = std::min(r * sl, 40.f * H / 1080); if (hor < 1e8f) { float g = satf((hor - y) / (5.f * r * std::sqrt(sl))); br *= .015f + .985f * g * std::sqrt(g); }   // thin out where lines crowd
        for (int yy = std::max(0, (int)(y - ex * 2)); yy <= std::min(H - 1, (int)(y + ex * 2 + 1)); yy++) {
          if (yy > hor) break; float e = (yy + .5f - y) / ex; f.add(x, yy, c.col * (br * std::exp(-e * e * 1.8f)));
        }
        hor = std::min(hor, y);
      }
    }
  });
}
static V3 skyCol(V3 d, f3 sun, float time, float glow) {
  F m = sat(dot(d, (V3)sun)), y = vmax(d.y, 0.f);
  V3 c = mix(V3(F(1.02f), F(.40f), F(.19f)), V3(F(.075f), F(.19f), F(.36f)), sat(vpow(y * F(3.3f), .75f)));
  c = c * (F(.40f) + F(.75f) * vpow(m, 3.f));
  c += V3(F(1.5f), F(.62f), F(.22f)) * (vpow(m, 18.f) * F(.55f)) + V3(F(2.2f), F(1.3f), F(.7f)) * (vpow(m, 240.f) * F(1.1f)) + V3(F(60.f), F(38.f), F(20.f)) * (sstep(.99965f, .99985f, dot(d, (V3)sun)) * F(glow));
  F iy = F(1.f) / vmax(d.y + F(.06f), .03f); V3 q(d.x * iy * F(.9f), F(time * .02f), d.z * iy * F(.55f) + F(time * .015f));   // cirrus, stretched by the wind
  F n = fbm(q + V3(fbm(q * F(2.f), 3) * F(1.2f)), 5), cl = sstep(.46f, .78f, n) * sstep(.0f, .16f, d.y);
  c = mix(c, V3(F(1.35f), F(.62f), F(.40f)) * (F(.35f) + F(1.2f) * vpow(m, 4.f)) + V3(F(.10f), F(.10f), F(.14f)), cl * F(.75f));
  return c;
}
static V3 ground(V3 p, V3 rd, F T, f3 sun, float px, V3 sunC) {
  F e = vmax(T * F(px * 1.5f), CELL * .9f);
  F hx = tex(Hm, p.x + e, p.z) - tex(Hm, p.x - e, p.z), hz = tex(Hm, p.x, p.z + e) - tex(Hm, p.x, p.z - e);
  F fn = sat(F(1.3f) - T * F(.09f));
  F n1 = fbm(V3(p.x * F(26.f), p.y * F(38.f), p.z * F(26.f)), 4), n2 = fbm(V3(p.x * F(3.f), p.y * F(5.f), p.z * F(3.f)), 4);
  V3 n = normalize(V3(-hx + (n1 - F(.47f)) * e * F(1.1f) * fn, F(2.f) * e, -hz + (fbm(V3(p.z * F(31.f), p.x * F(31.f), p.y * F(20.f)), 3) - F(.43f)) * e * F(1.1f) * fn));
  F slope = n.y, snow = sstep(.50f, .74f, slope + (n1 - F(.45f)) * F(.3f)) * sstep(.55f, 1.25f, p.y + (n2 - F(.45f)) * F(1.6f));
  V3 rock = mix(V3(F(.085f), F(.070f), F(.066f)), V3(F(.21f), F(.165f), F(.14f)), sat(n1 * F(1.5f) - F(.2f) + n2 * F(.3f)));
  F gr = sstep(.62f, .86f, slope) * sstep(1.1f, .25f, p.y); rock = mix(rock, V3(F(.055f), F(.062f), F(.030f)) * (F(.6f) + n1), gr);
  V3 alb = mix(rock, V3(F(.86f), F(.87f), F(.92f)), snow);
  F ao = tex(Ao, p.x, p.z), lit = sstep(-.05f, .06f, p.y - tex(Sh, p.x, p.z) + F(.028f));
  F nl = dot(n, (V3)sun), dif = sat(nl) * lit;
  V3 c = alb * (sunC * dif) + alb * V3(F(.21f), F(.30f), F(.48f)) * (ao * (F(.55f) + F(.45f) * n.y) * F(1.0f)) + alb * V3(F(.34f), F(.15f), F(.08f)) * (ao * sat(F(.5f) - n.z * F(.2f) + n.x * F(.4f)) * F(.34f));
  F fre = vpow(sat(F(1.f) + dot(n, rd)), 3.f); c += sunC * (fre * lit * snow * F(.12f));
  return c;
}
static V3 air(V3 o, V3 d, F T, F jit, f3 sun, V3 col, float time, int steps, V3 sunC) {
  F tm = vmin(T, 34.f), tr(1.f); V3 acc(F(0.f)); F m = sat(dot(d, (V3)sun));
  F ph = F(.16f) + F(.55f) * vpow(m, 5.f) + F(1.0f) * vpow(m, 40.f);
  F prev(0.f);
  for (int i = 0; i < steps; i++) {
    F u = (F((float)i) + jit) * F(1.f / steps), t = tm * u * u * F(.6f) + tm * u * F(.4f), dt = t - prev; prev = t; V3 p = o + d * t;
    F y = vmax(p.y, 0.f), mist = vexp(y * F(-5.2f)) * sat(fbm(V3(p.x * F(1.1f) + F(time * .05f), y * F(2.5f), p.z * F(1.1f) - F(time * .03f)), 3) * F(3.0f) - F(.62f));
    F den = mist * F(.62f) + vexp(y * F(-.70f)) * F(.050f) + F(.0045f);
    F lit = sstep(-.12f, .12f, p.y - tex(Sh, p.x, p.z));
    F a = vexp(-den * dt); V3 s = sunC * (ph * lit) + V3(F(.060f), F(.080f), F(.125f));
    acc += s * (tr * (F(1.f) - a)); tr *= a;
  }
  return col * tr + acc;
}
void sceneTerrain(Frame& f, float t, int cut, Film& film) {
  build(); static TextTex word(layout("worlds", .10f), .040f, 128);
  float el = cut == 1 ? .30f : cut == 2 ? .10f : mixf(.12f, .25f, sstepf(0, 7.5f, t)); f3 sun = normalize(f3(.52f, el, 1.f)); shadowSweep(sun);
  FlyCam a = terrainCam(t, cut), b = terrainCam(t + .5f / FPS, cut); float px = 2.f / H * a.fov;
  V3 sunC = V3(F(2.9f), F(1.38f), F(.62f)) * F(2.1f);
  float wave = cut ? 1e5f : t < 0 ? 0 : 1.2f + 34 * std::pow(t / .9f, 2.2f); if (t > .9f) wave = 1e5f;
  float wa = cut ? 0 : sstepf(1.0f, 2.4f, t) * (1 - sstepf(7.0f, 7.8f, t));
  rays(f, QUAL > 1 ? (H > 1440 ? 2 : 4) : 1, [&](F sx, F sy, F tm, F jit) {
    V3 o = mix((V3)a.o, (V3)b.o, tm), d = normalize(V3(sx * F(a.fov), (sy - F(a.shift)) * F(a.fov), F(1.f)));
    F T = march(o, d, F(.05f) + jit * F(.02f), 36.f, 380, px, 0xFFFF);
    F tw = sel(d.y < F(-1e-4f), -o.y / vmin(d.y, -1e-4f), F(1e5f)); M wat = tw < T; T = vmin(T, tw); M sk = T > F(100.f);
    V3 p = o + d * T, c = skyCol(d, sun, t, 1.f);
    if (wa > 0) {                                        // letters the size of mountains, standing behind the range
      F z = (F(27.f) - o.z) / d.z, k(1.f / 3.9f), X = o.x + d.x * z, Y = o.y + d.y * z; F dd = word.dist((X - F(-.3f)) * k, (Y - F(6.0f)) * k);
      F v = sat(F(.5f) - dd / (z * F(px * 1.1f) * k)) * F(wa), g = vexp(-vmax(dd, 0.f) * F(5.f)) * F(wa);
      c = mix(c, V3(F(1.9f), F(1.62f), F(1.35f)), v * F(.93f)) + V3(F(.10f), F(.055f), F(.035f)) * g;
    }
    if ((M)~(sk | wat)) c = sel(sk, c, ground(p, d, T, sun, px, sunC));
    if (wat) {
      F w = F(1.f) / (F(1.f) + T * T * F(.05f)), q(26.f), tt(t * .7f);
      F n1 = fbm(V3(p.x * q, tt, p.z * q * F(.8f)), 3) - F(.43f), n2 = fbm(V3(p.x * q * F(.9f) + F(50.f), tt + F(9.f), p.z * q), 3) - F(.43f);
      F calm = sat(fbm(V3(p.x * F(.9f), F(t * .05f), p.z * F(.9f)), 3) * F(2.4f) - F(.55f));
      V3 n = normalize(V3(n1 * (F(.012f) + F(.05f) * calm) , F(1.f), n2 * (F(.018f) + F(.09f) * calm)));
      V3 r = d - n * (F(2.f) * dot(n, d)); r.y = vmax(r.y, .004f); r = normalize(r); V3 q0 = V3(p.x, F(.004f), p.z);
      F t2 = march(q0, r, F(.03f), 30.f, 80, px * 2.5f, wat); M s2 = t2 > F(100.f); V3 p2 = q0 + r * t2;
      V3 rc = sel(s2, skyCol(r, sun, t, .5f), ground(p2, r, t2 + T, sun, px * 2, sunC));
      rc = air(q0, r, t2, jit, sun, rc, t, 7, sunC);
      F fr = F(.035f) + F(.965f) * vpow(sat(F(1.f) - dot(n, -d.x * n.x - d.y * n.y - d.z * n.z)), 5.f); fr = F(.06f) + F(.94f) * vpow(sat(F(1.f) + dot(d, n)), 4.f);
      c = sel(wat, rc * fr + V3(F(.006f), F(.018f), F(.024f)) * (F(1.f) - fr), c);
    }
    c = air(o, d, T, jit, sun, c, t, QUAL > 1 ? 14 : 20, sunC);
    F lm = sat((F(wave) - T) * F(.5f)); if (wave < 1e4f) { F edge = vexp(-vabs(F(wave) - T - F(1.f)) * F(.9f)) * F(1.4f); c = c * lm + V3(F(1.6f), F(.7f), F(.35f)) * (sel(sk, F(0.f), edge)); }
    return c;
  });
  if (wave < 1e4f) { LineCfg L; L.o = a.o; L.fov = a.fov; L.shift = a.shift; L.bright = 1.5f; L.weight = [&](float z) { return satf((z - a.o.z - wave) * .4f + .3f); }; drawLines(f, L); }
  film.exposure = .92f * (1 + 1.6f * std::exp(-std::max(t, 0.f) * 2.6f) * (cut == 0)); film.bloom = .13f; film.streak = .035f; film.sat = 1.05f;
}
