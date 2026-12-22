#include "font.h"
#include <map>
static std::map<char, Glyph> build() {
  std::map<char, Glyph> m;
  const float X = .66f, R = .33f, A = 1.f, D = -.34f, q = .275f;   // x-height, bowl radius, ascender, descender, arch radius
  auto L = [](float a, float b, float c, float d) { return Prim{0, a, b, c, d, 0}; };
  auto N = [](float a, float b, float c, float d, float m) { return Prim{0, a, b, c, d, m}; };   // m: bit0/bit1 = flush start/end (tangent join)
  auto Lr = [](float a, float b, float c, float d) { return Prim{1, a, b, c, d, 0}; };
  auto C = [](float x, float y, float r, float a0, float a1) { return Prim{2, x, y, r, a0, a1}; };
  auto O = [](float x, float y) { return Prim{3, x, y, 1.45f, 0, 0}; };
  const float S = .13f, B = .085f, V = .04f;                       // side bearings: stem, bowl, diagonal
  m[' '] = {{}, .30f, 0, 0};
  m['a'] = {{C(R, R, R, 0, 360), L(2 * R, 0, 2 * R, X)}, 2 * R, B, S};
  m['b'] = {{C(R, R, R, 0, 360), L(0, 0, 0, A)}, 2 * R, S, B};
  m['c'] = {{C(R, R, R, 48, 312)}, 1.72f * R, B, V};
  m['d'] = {{C(R, R, R, 0, 360), L(2 * R, 0, 2 * R, A)}, 2 * R, B, S};
  m['e'] = {{C(R, R, R, 0, 318), L(0, R, 2 * R, R)}, 2 * R, B, B};
  m['f'] = {{N(.13f, 0, .13f, A - .19f, 2), C(.32f, A - .19f, .19f, 82, 180), L(0, X, .33f, X)}, .34f, V, V};
  m['g'] = {{C(R, R, R, 0, 360), N(2 * R, X, 2 * R, -.02f, 2), C(R, -.02f, R, 208, 360)}, 2 * R, B, S};
  m['h'] = {{L(0, 0, 0, A), C(q, X - q, q, 0, 180), N(2 * q, 0, 2 * q, X - q, 2)}, 2 * q, S, S};
  m['i'] = {{L(0, 0, 0, X), O(0, .92f)}, 0, S, S};
  m['j'] = {{N(.12f, -.16f, .12f, X, 1), O(.12f, .92f), C(-.05f, -.16f, .17f, 280, 360)}, .12f, V, S};
  m['k'] = {{L(0, 0, 0, A), Lr(0, .23f, .43f, X), Lr(.15f, .36f, .47f, 0)}, .47f, S, V};
  m['l'] = {{L(0, 0, 0, A)}, 0, S, S};
  { float r = .225f; m['m'] = {{L(0, 0, 0, X), C(r, X - r, r, 0, 180), N(2 * r, 0, 2 * r, X - r, 2), C(3 * r, X - r, r, 0, 180), N(4 * r, 0, 4 * r, X - r, 2)}, 4 * r, S, S}; }
  m['n'] = {{L(0, 0, 0, X), C(q, X - q, q, 0, 180), N(2 * q, 0, 2 * q, X - q, 2)}, 2 * q, S, S};
  m['o'] = {{C(R, R, R, 0, 360)}, 2 * R, B, B};
  m['p'] = {{C(R, R, R, 0, 360), L(0, D, 0, X)}, 2 * R, S, B};
  m['q'] = {{C(R, R, R, 0, 360), L(2 * R, D, 2 * R, X)}, 2 * R, B, S};
  m['r'] = {{L(0, 0, 0, X), C(.25f, X - .25f, .25f, 68, 180)}, .34f, S, V};
  { float r = X / 4, d = .055f; m['s'] = {{C(r + 2 * d, 3 * r, r, 28, 90), N(r, X, r + 2 * d, X, 3), C(r, 3 * r, r, 90, 270), N(r, 2 * r, r + 2 * d, 2 * r, 3), C(r + 2 * d, r, r, -90, 90), N(r, 0, r + 2 * d, 0, 3), C(r, r, r, 208, 270)}, 2 * r + 2 * d, B, B}; }
  m['t'] = {{L(.15f, 0, .15f, .90f), L(0, X, .34f, X)}, .34f, V, V};
  m['u'] = {{N(0, q, 0, X, 1), C(q, q, q, 180, 360), L(2 * q, 0, 2 * q, X)}, 2 * q, S, S};
  m['v'] = {{Lr(0, X, .27f, 0), Lr(.27f, 0, .54f, X)}, .54f, V, V};
  m['w'] = {{Lr(0, X, .21f, 0), Lr(.21f, 0, .42f, X), Lr(.42f, X, .63f, 0), Lr(.63f, 0, .84f, X)}, .84f, V, V};
  m['x'] = {{Lr(0, 0, .48f, X), Lr(0, X, .48f, 0)}, .48f, V, V};
  m['y'] = {{Lr(0, X, .27f, 0), Lr(.13f, D, .54f, X)}, .54f, V, V};
  m['z'] = {{Lr(0, X, .48f, X), Lr(.48f, X, 0, 0), Lr(0, 0, .48f, 0)}, .48f, V + .03f, V + .03f};
  m['.'] = {{O(0, .03f)}, 0, .12f, .12f};
  m[','] = {{Lr(.03f, .04f, -.03f, -.13f)}, 0, .12f, .12f};
  m['\''] = {{L(0, .76f, 0, A)}, 0, .10f, .10f};
  m['-'] = {{L(0, R, .3f, R)}, .3f, .09f, .09f};
  m['?'] = {{C(.22f, .76f, .24f, -58, 168), Lr(.347f, .556f, .23f, .42f), L(.23f, .27f, .23f, .43f), O(.23f, .03f)}, .46f, B, B};
  m['O'] = {{C(.5f, .5f, .5f, 0, 360)}, 1.f, B, B};
  m['P'] = {{L(0, 0, 0, 1), N(0, 1, .3f, 1, 2), C(.3f, .72f, .28f, -90, 90), N(0, .44f, .3f, .44f, 2)}, .58f, S, V};
  m['0'] = {{C(.29f, .71f, .29f, 0, 180), C(.29f, .29f, .29f, 180, 360), N(0, .29f, 0, .71f, 3), N(.58f, .29f, .58f, .71f, 3)}, .58f, B, B};
  m['1'] = {{L(.2f, 0, .2f, 1), Lr(.2f, 1, 0, .82f)}, .2f, B, S};
  m['2'] = {{C(.27f, .73f, .27f, -38, 165), Lr(.483f, .564f, .0f, 0), L(0, 0, .55f, 0)}, .55f, B, B};
  m['3'] = {{C(.25f, .76f, .24f, -90, 150), C(.25f, .26f, .26f, -150, 90), }, .51f, B, B};
  m['4'] = {{L(.42f, 0, .42f, 1), Lr(.42f, 1, 0, .28f), L(0, .28f, .58f, .28f)}, .58f, B, B};
  m['5'] = {{L(.08f, 1, .54f, 1), N(.10f, 1, .058f, .53f, 2), C(.27f, .325f, .325f, -146, 133)}, .595f, B, B};
  m['6'] = {{C(.32f, .32f, .32f, 0, 360), C(.815f, .32f, .815f, 123, 180)}, .64f, B, B};
  m['7'] = {{L(0, 1, .52f, 1), Lr(.52f, 1, .15f, 0)}, .52f, V + .03f, V};
  m['8'] = {{C(.27f, .76f, .24f, 0, 360), C(.27f, .26f, .26f, 0, 360)}, .54f, B, B};
  m['9'] = {{C(.32f, .68f, .32f, 0, 360), C(-.175f, .68f, .815f, -57, 0)}, .64f, B, B};
  m['/'] = {{Lr(0, -.1f, .4f, 1.05f)}, .4f, V, V};
  return m;
}
const Glyph& glyph(char c) { static std::map<char, Glyph> m = build(); auto i = m.find(c); return i == m.end() ? m[' '] : i->second; }

Text layout(const std::string& s, float tr, float lead) {
  Text t; float x = 0, y = 0; bool first = true;
  for (char c : s) {
    if (c == '\n') { x = 0; y -= lead; first = true; continue; }
    const Glyph& g = glyph(c);
    if (!first) x += g.l;
    t.g.push_back({&g, x, y, c}); x += g.w; t.width = std::max(t.width, x); x += g.r + tr; first = false;
  }
  t.height = -y; return t;
}
float glyphDist(const Glyph& g, float x, float y, float w) {
  float d = 1e9f;
  for (auto& p : g.p) {
    float e;
    if (p.kind <= 1) {
      float dx = p.c - p.a, dy = p.d - p.b, l = std::sqrt(dx * dx + dy * dy); dx /= l; dy /= l;
      float u = (x - p.a) * dx + (y - p.b) * dy, v = std::fabs((x - p.a) * dy - (y - p.b) * dx);
      if (p.kind == 1) { float k = u < 0 ? -u : u > l ? u - l : 0; e = std::sqrt(k * k + v * v) - w; }
      else { int m = (int)p.e; float q0 = -u - (m & 1 ? .01f : w), q1 = u - l - (m & 2 ? .01f : w), qx = std::max(q0, q1), qy = v - w;
        if (qx > 0 || qy > 0) e = std::sqrt(std::max(qx, 0.f) * std::max(qx, 0.f) + std::max(qy, 0.f) * std::max(qy, 0.f));
        else e = std::max(qy, std::max(m & 1 ? -9.f : q0, m & 2 ? -9.f : q1)); }      // flush ends leave no crease inside the stroke
    } else if (p.kind == 2) {
      float X = x - p.a, Y = y - p.b, r = std::sqrt(X * X + Y * Y), rad = std::fabs(r - p.c) - w, span = p.e - p.d;
      if (span >= 359.9f) e = rad;
      else {
        float a = std::atan2(Y, X) * 57.29578f - p.d; a -= 360 * std::floor(a / 360);
        if (a <= span) e = rad;
        else {
          e = 1e9f;
          for (int k = 0; k < 2; k++) {
            float th = (k ? p.e : p.d) * .01745329f, c = std::cos(th), s = std::sin(th);
            float al = X * c + Y * s - p.c, ta = (-X * s + Y * c) * (k ? 1 : -1);   // ta>0 beyond the end
            float qy = std::max(std::fabs(al) - w, 0.f); e = std::min(e, std::sqrt(ta * ta + qy * qy));
          }
        }
      }
    } else e = std::sqrt((x - p.a) * (x - p.a) + (y - p.b) * (y - p.b)) - w * p.c;
    d = std::min(d, e);
  }
  return d;
}
void drawText(Frame& f, const Text& t, float cx, float cy, float size, float w, f3 col, const std::function<GA(int)>& an, bool center) {
  float ox = center ? cx - t.width * size * .5f : cx;
  parFor(t.size(), [&](int i, int) {
    auto& g = t.g[i]; if (g.g->p.empty()) return;
    GA a; if (an) a = an(i); if (a.a <= 0.0005f) return;
    float px = 2.f / H / size / a.s, bl = std::max(px * 1.1f, a.blur), pad = w * 1.6f + bl;
    float gx = ox + (g.x + a.dx) * size, gy = cy + (g.y + a.dy) * size, sc = size * a.s;
    float mx = g.g->w * .5f;                                     // scale about glyph centre
    auto X2 = [&](float x) { return (gx + mx * size + (x - mx) * sc + asp()) * .5f * H; };
    int x0 = std::max(0, (int)X2(-pad - .2f)), x1 = std::min(W - 1, (int)X2(g.g->w + pad + .05f) + 1);
    int y0 = std::max(0, (int)((1 - (gy + (1 + pad) * sc)) * .5f * H)), y1 = std::min(H - 1, (int)((1 - (gy + (-.36f - pad) * sc)) * .5f * H) + 1);
    float k = 1.f / (1 + a.blur / (w * 2));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float lx = ((x + .5f) * 2 / H - asp() - gx - mx * size) / sc + mx, ly = (1 - (y + .5f) * 2 / H - gy) / sc;
      float d = glyphDist(*g.g, lx, ly, w), c = satf(.5f - d / bl); if (c <= 0) continue;
      c = c * c * (3 - 2 * c); f.add(x, y, col * (c * a.a * k));
    }
  });
}
TextTex::TextTex(const Text& t, float wt, float res, float pad) {
  res *= std::max(1.f, H / 1080.f); width = t.width; w = (int)((t.width + 2 * pad) * res) + 2; h = (int)((1.4f + 2 * pad) * res) + 2; sx = sy = res; x0 = -t.width * .5f - pad; y0 = -.4f - pad;
  d.assign((size_t)w * h, 9.f);
  parFor(h, [&](int y, int) { for (int x = 0; x < w; x++) {
    float X = x / sx + x0 + t.width * .5f, Y = y / sy + y0, m = 9;
    for (auto& g : t.g) if (!g.g->p.empty() && X > g.x - m - .3f && X < g.x + g.g->w + m + .3f) m = std::min(m, glyphDist(*g.g, X - g.x, Y - g.y, wt));
    d[(size_t)y * w + x] = m; } });
}
F TextTex::dist(F x, F y) const {
  F X = clamp((x - F(x0)) * F(sx), 0.f, w - 1.01f), Y = clamp((y - F(y0)) * F(sy), 0.f, h - 1.01f);
  F xi = vfloor(X), yi = vfloor(Y), fx = X - xi, fy = Y - yi; I i = toI(yi) * I(w) + toI(xi);
  const float* p = d.data();
  return mix(mix(gather(p, i), gather(p, i + I(1)), fx), mix(gather(p, i + I(w)), gather(p, i + I(w + 1)), fx), fy);
}
float TextTex::dist1(float x, float y) const {
  float X = clampf((x - x0) * sx, 0, w - 1.01f), Y = clampf((y - y0) * sy, 0, h - 1.01f); int xi = (int)X, yi = (int)Y; float fx = X - xi, fy = Y - yi;
  const float* p = &d[(size_t)yi * w + xi]; return mixf(mixf(p[0], p[1], fx), mixf(p[w], p[w + 1], fx), fy);
}
