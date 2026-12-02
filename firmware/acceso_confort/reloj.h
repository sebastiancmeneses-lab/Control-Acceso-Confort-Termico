/**
 * @file reloj.h
 * @brief Reloj de 24 h y temporizador construidos sobre millis() (sin RTC).
 */
#ifndef RELOJ_H
#define RELOJ_H
#include <Arduino.h>

/** @brief Temporizador no bloqueante, seguro ante el desbordamiento de millis(). */
struct Temporizador {
  unsigned long inicio = 0;    ///< Instante de arranque
  unsigned long duracion = 0;  ///< Duracion en ms
  /** @param ms Duracion del temporizador. */
  void iniciar(unsigned long ms) { inicio = millis(); duracion = ms; }
  /** @return true si ya transcurrio la duracion. */
  bool vencido() const { return millis() - inicio >= duracion; }
  /** @return Segundos restantes, redondeados hacia arriba. */
  unsigned int restanteSeg() const {
    unsigned long t = millis() - inicio;
    return t >= duracion ? 0 : (duracion - t + 999) / 1000;
  }
};

/** @brief Ajusta la hora. @param minutosDelDia 0..1439. */
void relojAjustar(unsigned int minutosDelDia);
/** @brief Acumula los segundos transcurridos; llamar con frecuencia. */
void relojActualizar();
/** @return Minutos transcurridos desde las 00:00. */
unsigned int relojMinutos();
#endif
