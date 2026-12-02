/** @file pmv.h @brief Modelo de Fanger (PMV) segun ISO 7730. */
#ifndef PMV_H
#define PMV_H
/**
 * @brief Calcula el voto medio previsto.
 * @param ta Temperatura del aire (C).  @param tr Temperatura radiante media (C).
 * @param va Velocidad del aire (m/s).  @param hr Humedad relativa (%).
 * @param met Actividad (met).          @param clo Ropa (clo).
 * @return PMV, de -3 (frio) a +3 (calor) en condiciones normales.
 */
float calcularPmv(float ta, float tr, float va, float hr, float met, float clo);
#endif
