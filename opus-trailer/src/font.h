// font.h - "Opus Mono-line": a typeface drawn from nothing but lines and arcs.
#pragma once
#include "engine.h"
struct Prim { int kind; float a, b, c, d, e; };   // 0 line butt, 1 line round, 2 arc(cx,cy,r,a0,a1 deg), 3 dot(cx,cy,r-multiple)
struct Glyph { std::vector<Prim> p; float w, l, r; };
const Glyph& glyph(char c);
struct Text {
  struct G { const Glyph* g; float x, y; char c; };
  std::vector<G> g; float width = 0, height = 0;
  int size() const { return (int)g.size(); }
};
Text layout(const std::string& s, float tracking = 0, float leading = 1.5f);  // cap height = 1 unit, x from 0
float glyphDist(const Glyph& g, float x, float y, float w);    // signed distance to stroke, half-width w
struct GA { float a = 1, blur = 0, dx = 0, dy = 0, s = 1; };   // per-glyph animation
void drawText(Frame& f, const Text& t, float cx, float cy, float size, float w, f3 col, const std::function<GA(int)>& an = nullptr, bool center = true);
// distance field baked to a grid for use inside ray scenes
struct TextTex {
  int w, h; float x0, y0, sx, sy; std::vector<float> d; float width;
  TextTex(const Text& t, float weight, float res = 96, float pad = 0.6f);
  F dist(F x, F y) const;     // x centred on the text, y from baseline
  float dist1(float x, float y) const;
};
