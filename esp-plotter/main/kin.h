// Kinematika: ubah sumbu alat (x,y) <-> motor (a,b). Linear, jadi berlaku untuk posisi maupun selisih.
// kin=0 CoreXY (a = x+y, b = x-y), kin=1 XY biasa / kartesian (a = x, b = y).
// swapXY=1 menukar sumbu x dan y. Arah tiap motor dibalik lewat invA/invB.
#pragma once
#include "settings.h"

static inline void kin_to_motor(float x, float y, float* a, float* b) {
  if (CFG(swapXY) != 0) { float t = x; x = y; y = t; }
  if (CFG(kin) != 0) { *a = x; *b = y; }
  else { *a = x + y; *b = x - y; }
}

static inline void kin_to_xy(float a, float b, float* x, float* y) {
  float u, v;
  if (CFG(kin) != 0) { u = a; v = b; }
  else { u = (a + b) * 0.5f; v = (a - b) * 0.5f; }
  if (CFG(swapXY) != 0) { *x = v; *y = u; }
  else { *x = u; *y = v; }
}
