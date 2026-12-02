/** @file interfaz.h @brief LCD 16x2, LED RGB y buzzer sin bloqueos. */
#ifndef INTERFAZ_H
#define INTERFAZ_H
#include <Arduino.h>

/** @brief Patron visual y sonoro. */
enum Senal : uint8_t {
  SENAL_REPOSO, SENAL_ESPERA, SENAL_ACCESO, SENAL_ERROR,
  SENAL_BLOQUEO, SENAL_ALARMA, SENAL_ADMIN
};

/** @brief Inicia la LCD y configura los pines del LED y del buzzer. */
void interfazIniciar();
/** @brief Escribe una linea completa; solo toca la LCD si el texto cambia. */
void interfazLinea(uint8_t fila, const char *texto);
/** @brief Selecciona el patron de LED y buzzer. */
void interfazSenal(Senal s);
/** @brief Tarea: actualiza parpadeos y pitidos. */
void interfazActualizarSenales();
#endif
