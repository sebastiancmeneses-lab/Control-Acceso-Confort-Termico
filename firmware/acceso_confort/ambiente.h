/** @file ambiente.h @brief Sensores ambientales, PMV y control del ventilador. */
#ifndef AMBIENTE_H
#define AMBIENTE_H
#include <Arduino.h>

/** @brief Ultimas mediciones y resultado del control. */
struct Ambiente {
  float temperatura;    ///< Temperatura del aire en grados Celsius
  float humedad;        ///< Humedad relativa en porcentaje
  float radiante;       ///< Temperatura radiante (solo con USAR_NTC)
  float pmv;            ///< Ultimo PMV de control
  uint8_t luz;          ///< Porcentaje de iluminacion
  uint8_t ocupantes;    ///< Usuarios dentro de la oficina
  bool valido;          ///< false si el DHT no responde
  bool ventilador;      ///< true con el rele activado
};

/** @brief Fija el rele apagado, habilita su pin e inicia el DHT. */
void ambienteIniciar();
void ambienteLeerDht();      ///< Tarea: DHT
void ambienteLeerAnalogos(); ///< Tarea: luz y temperatura radiante
void ambienteControlar();    ///< Tarea: PMV y ventilador
/** @brief Marca si el usuario @p i esta dentro. */
void ambientePresencia(uint8_t i, bool dentro);
/** @return Estado ambiental actual. */
const Ambiente &ambiente();
#endif
