// The scene's building blocks: boxes (rectangles) and triangle shapes.
#pragma once

#include "renderer/DrawList.h"

namespace dk {

// Box centred at (cx, cy, cz) with size (w, h, d).
void drawBox(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
             float r, float g, float b);
void drawBoxC(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
              const float c[3]);

// Four-sided pyramid: base at cy, apex at cy + h.
void drawPyramid(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
                 float r, float g, float b);

// Triangular prism along z (a gable roof).
void drawTriPrism(DrawList &dl, float cx, float cy, float cz, float w, float h,
                  float depth, float r, float g, float b);

// Disc that always faces the camera (sun, moon, lamp glow).
void drawBillboardDisc(DrawList &dl, const float c[3], float radius,
                       const float right[3], const float up[3],
                       float r, float g, float b, float a);

// Local frame helper: move, rotate around Y, scale uniformly.
void beginPlace(DrawList &dl, float x, float y, float z, float rotY, float s);
void endPlace(DrawList &dl);

} // namespace dk
