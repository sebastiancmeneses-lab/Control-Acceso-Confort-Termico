/**
 * @file usuarios.h
 * @brief Usuarios, perfiles, horarios y contrasenas persistentes en EEPROM.
 */
#ifndef USUARIOS_H
#define USUARIOS_H
#include <Arduino.h>
#include "config.h"

const uint8_t NUM_USUARIOS = 3;   ///< El profesor limita a 3 usuarios
const uint8_t NUM_ROLES = 4;      ///< Perfiles: gerente, coordinador, operario, seguridad
const uint8_t HISTORIAL = 3;      ///< Claves anteriores que no se pueden repetir

/** @brief Perfil de la empresa con su horario y preferencia termica. */
struct Rol {
  const char *nombre;         ///< Nombre mostrado en la LCD
  unsigned int desde;         ///< Inicio de la franja, en minutos del dia
  unsigned int hasta;         ///< Fin de la franja (exclusivo), en minutos del dia
  float met;                  ///< Actividad metabolica supuesta
  float clo;                  ///< Aislamiento de la ropa supuesto
  float umbralPmv;            ///< PMV a partir del cual se ventila
};
/** @brief Tabla de perfiles con horario y preferencia termica. */
extern const Rol ROLES[NUM_ROLES];

/** @brief Registro que se guarda en EEPROM. */
struct Usuario {
  uint8_t uidLen;                        ///< Longitud del UID de la tarjeta (0 = sin tarjeta)
  uint8_t uid[10];                       ///< UID de la tarjeta
  uint8_t rol;                           ///< Indice del perfil en ROLES
  uint8_t activo;                        ///< 1 si la tarjeta esta habilitada
  uint8_t usos;                          ///< Accesos con la clave actual
  char pin[PIN_MAX + 1];                 ///< Clave vigente
  char historial[HISTORIAL][PIN_MAX + 1]; ///< Claves anteriores, la mas reciente primero
};

/** @return true si la EEPROM tenia datos validos o se cargaron los de simulacion. */
bool usuariosIniciar();
/** @brief Escribe los usuarios en EEPROM (solo bytes que cambian). */
void usuariosGuardar();
/** @return Referencia al usuario @p i (0..2). */
Usuario &usuario(uint8_t i);
/** @return Indice del usuario con ese UID o -1. */
int8_t usuarioPorUid(const uint8_t *uid, uint8_t len);
/**
 * @brief Asigna una tarjeta a un puesto y restablece su clave inicial.
 * @return false si la tarjeta ya pertenece a otro puesto.
 */
bool usuarioAsignarTarjeta(uint8_t i, const uint8_t *uid, uint8_t len, bool forzarCambio);
/** @return true si @p minutos esta dentro de la franja del rol de @p i. */
bool usuarioEnHorario(uint8_t i, unsigned int minutos);
/** @return true si la clave es distinta de la actual y de las anteriores. */
bool usuarioCambiarPin(uint8_t i, const char *nuevo);
/** @return Clave inicial del puesto @p i. */
const char *pinInicial(uint8_t i);
#endif
