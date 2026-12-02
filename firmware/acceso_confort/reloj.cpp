/** @file reloj.cpp @brief Implementacion del reloj por millis(). */
#include "reloj.h"

static unsigned long segundosDia = 8UL * 3600; ///< Segundos desde las 00:00 (inicia 08:00)
static unsigned long marca = 0;                ///< Ultimo instante contado de millis()

void relojAjustar(unsigned int minutosDelDia) {
  segundosDia = (unsigned long)minutosDelDia * 60;
  marca = millis();
}

void relojActualizar() {
  while (millis() - marca >= 1000) {   // la resta sin signo tolera el desbordamiento
    marca += 1000;
    segundosDia = (segundosDia + 1) % 86400UL;
  }
}

unsigned int relojMinutos() { return segundosDia / 60; }
