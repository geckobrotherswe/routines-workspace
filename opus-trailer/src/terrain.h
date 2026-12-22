#pragma once
#include "scenes.h"
struct LineCfg {
  f3 o; float fov = .5f, shift = 0, amp = 1, zmax = 24, bright = 1; f3 col = IVORY;
  std::function<float(float z)> weight = [](float) { return 1.f; };         // per-slice brightness
  std::function<float(float x, float z)> disp = nullptr;                    // extra displacement
};
float terrainH(float x, float z);
void drawLines(Frame&, const LineCfg&);
struct FlyCam { f3 o; float fov, shift; };
FlyCam terrainCam(float t, int cut);
const float LINE_DZ = .11f;
