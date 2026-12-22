#pragma once
#include "font.h"
// Every scene is a pure function of time: same t in, same picture out.
void scenePrompt(Frame&, float t, Film&);
void scenePoint(Frame&, float t, Film&);
void sceneTerrain(Frame&, float t, int cut, Film&);
void sceneLight(Frame&, float t, int cut, Film&);
void sceneGravity(Frame&, float t, int cut, Film&);
void sceneInfinity(Frame&, float t, int cut, Film&);
void sceneLife(Frame&, float t, int cut, Film&);
void sceneSilence(Frame&, float t, Film&);
void sceneTitle(Frame&, float t, Film&);
const f3 CLAY(1.0f, .36f, .19f), IVORY(.94f, .90f, .82f);
