// simd.h - a tiny "GLSL in C++": 16 pixels at a time on AVX-512.
#pragma once
#include <immintrin.h>
#include <cmath>
#include <cstdint>
#include <algorithm>

typedef __mmask16 M;
struct F {
  __m512 v;
  F() {}
  F(float f) : v(_mm512_set1_ps(f)) {}
  F(__m512 a) : v(a) {}
};
struct I {
  __m512i v;
  I() {}
  I(int i) : v(_mm512_set1_epi32(i)) {}
  I(__m512i a) : v(a) {}
};
#define OP(o, f) static inline F operator o(F a, F b) { return f(a.v, b.v); }
OP(+, _mm512_add_ps) OP(-, _mm512_sub_ps) OP(*, _mm512_mul_ps) OP(/, _mm512_div_ps)
#undef OP
static inline F operator-(F a) { return F(0.f) - a; }
static inline F& operator+=(F& a, F b) { return a = a + b; }
static inline F& operator-=(F& a, F b) { return a = a - b; }
static inline F& operator*=(F& a, F b) { return a = a * b; }
static inline M operator<(F a, F b) { return _mm512_cmp_ps_mask(a.v, b.v, _CMP_LT_OQ); }
static inline M operator>(F a, F b) { return _mm512_cmp_ps_mask(a.v, b.v, _CMP_GT_OQ); }
static inline I operator+(I a, I b) { return _mm512_add_epi32(a.v, b.v); }
static inline I operator*(I a, I b) { return _mm512_mullo_epi32(a.v, b.v); }
static inline I operator^(I a, I b) { return _mm512_xor_si512(a.v, b.v); }
static inline I operator&(I a, I b) { return _mm512_and_si512(a.v, b.v); }
template <int N> static inline I shr(I a) { return _mm512_srli_epi32(a.v, N); }
static inline F sel(M m, F a, F b) { return _mm512_mask_blend_ps(m, b.v, a.v); }
static inline F fma(F a, F b, F c) { return _mm512_fmadd_ps(a.v, b.v, c.v); }
static inline F vmin(F a, F b) { return _mm512_min_ps(a.v, b.v); }
static inline F vmax(F a, F b) { return _mm512_max_ps(a.v, b.v); }
static inline F vabs(F a) { return _mm512_abs_ps(a.v); }
static inline F vsqrt(F a) { return _mm512_sqrt_ps(_mm512_max_ps(a.v, _mm512_setzero_ps())); }
static inline F rsqrt(F a) {
  F r = _mm512_rsqrt14_ps(a.v);
  return r * (F(1.5f) - F(0.5f) * a * r * r);
}
static inline F vfloor(F a) { return _mm512_roundscale_ps(a.v, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC); }
static inline F vround(F a) { return _mm512_roundscale_ps(a.v, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC); }
static inline F fract(F a) { return a - vfloor(a); }
static inline F clamp(F a, F lo, F hi) { return vmin(vmax(a, lo), hi); }
static inline F sat(F a) { return clamp(a, 0.f, 1.f); }
static inline F mix(F a, F b, F t) { return a + (b - a) * t; }
static inline F sstep(F a, F b, F x) { F t = sat((x - a) / (b - a)); return t * t * (F(3.f) - F(2.f) * t); }
static inline I toI(F a) { return _mm512_cvttps_epi32(a.v); }
static inline F toF(I a) { return _mm512_cvtepi32_ps(a.v); }
static inline F load(const float* p) { return _mm512_loadu_ps(p); }
static inline void store(float* p, F a) { _mm512_storeu_ps(p, a.v); }
static inline F gather(const float* p, I i) { return _mm512_i32gather_ps(i.v, p, 4); }
static inline F iota() { return _mm512_set_ps(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0); }
static inline F vsin(F x) {
  F k = vround(x * F(0.318309886f));
  F r = fma(k, F(-3.140625f), x); r = fma(k, F(-9.67653589793e-4f), r);
  F r2 = r * r;
  F p = fma(fma(fma(F(2.6e-6f), r2, F(-1.98e-4f)), r2, F(8.3333e-3f)), r2, F(-0.16666667f));
  p = fma(p * r2, r, r);
  I odd = _mm512_slli_epi32(toI(k).v, 31);
  return _mm512_castsi512_ps(_mm512_xor_si512(_mm512_castps_si512(p.v), odd.v));
}
static inline F vcos(F x) { return vsin(x + F(1.57079633f)); }
static inline F exp2v(F x) {
  x = clamp(x, -120.f, 120.f);
  F fl = vfloor(x), f = x - fl;
  F p = fma(fma(fma(fma(fma(F(1.8775767e-3f), f, F(8.9893397e-3f)), f, F(5.5826318e-2f)), f, F(2.4015361e-1f)), f, F(6.9315308e-1f)), f, F(1.f));
  return _mm512_scalef_ps(p.v, fl.v);
}
static inline F vexp(F x) { return exp2v(x * F(1.44269504f)); }
static inline F log2v(F x) {
  F e = _mm512_getexp_ps(x.v), m = _mm512_getmant_ps(x.v, _MM_MANT_NORM_1_2, _MM_MANT_SIGN_src);
  F p = fma(fma(fma(fma(fma(F(-3.4436006e-2f), m, F(3.1821337e-1f)), m, F(-1.2315303f)), m, F(2.5988452f)), m, F(-3.3241990f)), m, F(3.1157899f));
  return fma(p, m - F(1.f), e);
}
static inline F vpow(F a, F b) { return exp2v(b * log2v(vmax(a, 1e-12f))); }
static inline F atan2v(F y, F x) {
  F ax = vabs(x), ay = vabs(y);
  F a = vmin(ax, ay) / vmax(vmax(ax, ay), 1e-20f), s = a * a;
  F r = fma(fma(fma(F(-0.0464964749f), s, F(0.15931422f)), s, F(-0.327622764f)) * s, a, a);
  r = sel(ay > ax, F(1.57079637f) - r, r);
  r = sel(x < F(0.f), F(3.14159274f) - r, r);
  return sel(y < F(0.f), -r, r);
}

struct V3 {
  F x, y, z;
  V3() {}
  V3(F a) : x(a), y(a), z(a) {}
  V3(F a, F b, F c) : x(a), y(b), z(c) {}
};
static inline V3 operator+(V3 a, V3 b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 operator-(V3 a, V3 b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 operator*(V3 a, V3 b) { return V3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline V3 operator*(V3 a, F b) { return V3(a.x * b, a.y * b, a.z * b); }
static inline V3& operator+=(V3& a, V3 b) { return a = a + b; }
static inline F dot(V3 a, V3 b) { return fma(a.x, b.x, fma(a.y, b.y, a.z * b.z)); }
static inline V3 cross(V3 a, V3 b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline F length(V3 a) { return vsqrt(dot(a, a)); }
static inline V3 normalize(V3 a) { return a * rsqrt(vmax(dot(a, a), 1e-20f)); }
static inline V3 sel(M m, V3 a, V3 b) { return V3(sel(m, a.x, b.x), sel(m, a.y, b.y), sel(m, a.z, b.z)); }
static inline V3 mix(V3 a, V3 b, F t) { return a + (b - a) * t; }

// scalar companions
struct f3 {
  float x, y, z;
  f3(float a = 0) : x(a), y(a), z(a) {}
  f3(float a, float b, float c) : x(a), y(b), z(c) {}
  operator V3() const { return V3(F(x), F(y), F(z)); }
};
static inline f3 operator+(f3 a, f3 b) { return f3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline f3 operator-(f3 a, f3 b) { return f3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline f3 operator*(f3 a, float b) { return f3(a.x * b, a.y * b, a.z * b); }
static inline f3 operator*(f3 a, f3 b) { return f3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline float dot(f3 a, f3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline f3 cross(f3 a, f3 b) { return f3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline f3 normalize(f3 a) { return a * (1.f / std::sqrt(dot(a, a) + 1e-20f)); }
static inline f3 mix(f3 a, f3 b, float t) { return a + (b - a) * t; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float satf(float x) { return clampf(x, 0, 1); }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float sstepf(float a, float b, float x) { float t = satf((x - a) / (b - a)); return t * t * (3 - 2 * t); }
static inline float easeOut(float x, float p = 3) { return 1 - std::pow(1 - satf(x), p); }
static inline float easeIn(float x, float p = 3) { return std::pow(satf(x), p); }
static inline float easeIO(float x) { x = satf(x); return x * x * x * (x * (x * 6 - 15) + 10); }

// ---- hashing & noise ----
static inline I ihash(I h) {
  h = h ^ shr<15>(h); h = h * I(0x2c1b3c6d); h = h ^ shr<12>(h); h = h * I(0x297a2d39); return h ^ shr<15>(h);
}
static inline F h01(I h) { return toF(shr<8>(h)) * F(1.f / 16777216.f); }
static inline I lat(I x, I y, I z) { return x * I(0x1f123bb5) ^ y * I(0x5f356495) ^ z * I(0x6c8e9cf5); }
static inline F quint(F t) { return t * t * t * (t * (t * F(6.f) - F(15.f)) + F(10.f)); }
static inline F vnoise(V3 p) {  // value noise, 0..1
  F fx = vfloor(p.x), fy = vfloor(p.y), fz = vfloor(p.z);
  F u = quint(p.x - fx), v = quint(p.y - fy), w = quint(p.z - fz);
  I x = toI(fx), y = toI(fy), z = toI(fz);
  I x0 = x * I(0x1f123bb5), x1 = (x + I(1)) * I(0x1f123bb5);
  I y0 = y * I(0x5f356495), y1 = (y + I(1)) * I(0x5f356495);
  I z0 = z * I(0x6c8e9cf5), z1 = (z + I(1)) * I(0x6c8e9cf5);
  auto H = [](I h) { h = h ^ shr<15>(h); h = h * I(0x2c1b3c6d); h = h ^ shr<13>(h); return h01(h * I(0x297a2d39)); };
  F a = mix(mix(H(x0 ^ y0 ^ z0), H(x1 ^ y0 ^ z0), u), mix(H(x0 ^ y1 ^ z0), H(x1 ^ y1 ^ z0), u), v);
  F b = mix(mix(H(x0 ^ y0 ^ z1), H(x1 ^ y0 ^ z1), u), mix(H(x0 ^ y1 ^ z1), H(x1 ^ y1 ^ z1), u), v);
  return mix(a, b, w);
}
static inline F fbm(V3 p, int oct) {
  F s(0.f), a(0.5f);
  for (int i = 0; i < oct; i++) {
    s += a * vnoise(p);
    a *= F(0.5f);
    p = V3(p.x * F(1.616f) - p.z * F(1.212f) + F(17.3f), p.y * F(2.03f) + F(5.1f), p.x * F(1.212f) + p.z * F(1.616f) - F(9.7f));
  }
  return s;
}
// scalar rng / noise
static inline uint32_t uhash(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
struct Rng {
  uint64_t s;
  Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567) { u(); u(); }
  inline uint32_t u() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)((s * 0x2545F4914F6CDD1Dull) >> 32); }
  inline float f() { return (u() >> 8) * (1.f / 16777216.f); }
  inline float g() { float a = f() + 1e-9f, b = f(); return std::sqrt(-2 * std::log(a)) * std::cos(6.2831853f * b); }
};
static inline float hf(uint32_t i) { return (uhash(i) >> 8) * (1.f / 16777216.f); }
static inline float noise1(float x, uint32_t seed = 0) {
  float f = std::floor(x), t = x - f; t = t * t * t * (t * (t * 6 - 15) + 10);
  uint32_t i = (uint32_t)(int)f + seed * 7919u;
  return mixf(hf(i), hf(i + 1), t) * 2 - 1;
}
