// timeline.h - one clock for picture and sound. 120 bpm: a beat is 0.5 s, a bar is 2 s.
#pragma once
#include <string>
#include <vector>
#include "simd.h"
const float T_ENTER = 6.35f, T_REPLY = 7.25f, T_FALL = 9.0f, T_POINT = 10, T_STRING = 14, T_FIELD = 18, T_DROP = 22, T_LIGHT = 30, T_GRAV = 36,
            T_INF = 44, T_LIFE = 50, T_MONT = 56, T_STOP = 60, T_TITLE = 68, T_END = 80, T_LEN = 88.5f;
static const std::string PROMPT = "make a trailer for yourself.\neverything in code.\ndon't ask me for anything, just do it.", REPLY = "say no more.", LAST = "what should we make next?";
struct Key { float t; char c; };
static std::vector<Key> typing(const std::string& s, float t0, float cps, uint32_t seed) {
  std::vector<Key> k; float t = t0; int i = 0;
  for (char c : s) { k.push_back({t, c}); float d = (.62f + .85f * hf(seed + i * 3)) / cps; if (c == '\n') d += .16f; if (c == ',') d += .10f; if (c == ' ') d *= .8f; t += d; i++; }
  return k;
}
static std::vector<Key> promptKeys() { return typing(PROMPT, 1.05f, 19.5f, 12); }
static std::vector<Key> replyKeys() { return typing(REPLY, T_REPLY, 26, 77); }
static std::vector<Key> lastKeys() { return typing(LAST, T_END + 1.6f, 17, 99); }
struct Shot { float t; int scene, cut; float lt; };           // 0 terrain 1 light 2 gravity 3 infinity 4 life
static const Shot MONTAGE[] = {{56.f, 2, 1, .2f}, {56.5f, 0, 1, .5f}, {57.f, 1, 1, .3f}, {57.5f, 4, 1, .2f}, {58.f, 3, 1, .3f}, {58.25f, 2, 2, .1f}, {58.5f, 1, 2, .4f}, {58.75f, 0, 2, .3f},
  {59.f, 4, 2, .3f}, {59.25f, 3, 2, .2f}, {59.5f, 2, 1, 1.6f}, {59.625f, 1, 1, 1.9f}, {59.75f, 3, 1, 1.6f}, {59.875f, 2, 2, .9f}, {60.f, -1, 0, 0}};
