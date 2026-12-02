/** @file pmv.cpp @brief Algoritmo iterativo de la norma ISO 7730. */
#include "pmv.h"
#include <math.h>

float calcularPmv(float ta, float tr, float va, float hr, float met, float clo) {
  const float pa = hr * 10.0f * exp(16.6536f - 4030.183f / (ta + 235.0f));
  const float icl = 0.155f * clo;
  const float m = met * 58.15f;
  const float fcl = icl <= 0.078f ? 1.0f + 1.29f * icl : 1.05f + 0.645f * icl;
  const float hcf = 12.1f * sqrt(va);
  const float taa = ta + 273.0f, tra = tr + 273.0f;
  const float tcla = taa + (35.5f - ta) / (3.5f * (6.45f * icl + 0.1f));
  const float p1 = icl * fcl, p2 = p1 * 3.96f, p3 = p1 * 100.0f, p4 = p1 * taa;
  const float p5 = 308.7f - 0.028f * m + p2 * pow(tra / 100.0f, 4);
  float xn = tcla / 100.0f, xf = tcla / 50.0f, hc = hcf;
  for (int n = 0; n < 150 && fabs(xn - xf) > 0.00015f; n++) {
    xf = (xf + xn) / 2.0f;
    float hcn = 2.38f * pow(fabs(100.0f * xf - taa), 0.25f);
    hc = hcf > hcn ? hcf : hcn;
    xn = (p5 + p4 * hc - p2 * pow(xf, 4)) / (100.0f + p3 * hc);
  }
  const float tcl = 100.0f * xn - 273.0f;
  const float hl1 = 3.05e-3f * (5733.0f - 6.99f * m - pa);
  const float hl2 = m > 58.15f ? 0.42f * (m - 58.15f) : 0.0f;
  const float hl3 = 1.7e-5f * m * (5867.0f - pa);
  const float hl4 = 0.0014f * m * (34.0f - ta);
  const float hl5 = 3.96f * fcl * (pow(xn, 4) - pow(tra / 100.0f, 4));
  const float hl6 = fcl * hc * (tcl - ta);
  const float ts = 0.303f * exp(-0.036f * m) + 0.028f;
  return ts * (m - hl1 - hl2 - hl3 - hl4 - hl5 - hl6);
}
