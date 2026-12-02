/** @file usuarios.cpp @brief Gestion de usuarios y EEPROM. */
#include "usuarios.h"
#include <EEPROM.h>

const Rol ROLES[NUM_ROLES] = {
  // nombre      desde     hasta    met   clo  umbral
  {"GERENTE",        0,   24 * 60, 1.2f, 0.7f, 0.3f},
  {"COORDINA",  7 * 60,   19 * 60, 1.2f, 0.7f, 0.5f},
  {"OPERARIO",  6 * 60,   18 * 60, 1.6f, 0.7f, 0.5f},
  {"SEGURIDAD",      0,   24 * 60, 1.4f, 0.7f, 0.5f},
};

/** @brief Imagen completa guardada en EEPROM. */
struct Memoria {
  uint16_t firma;           ///< Marca que identifica datos validos
  Usuario u[NUM_USUARIOS];  ///< Los tres usuarios
  uint8_t suma;             ///< Suma de control de los usuarios
};
static const uint16_t FIRMA = 0xAC02; ///< Valor esperado de Memoria::firma
static Memoria mem;                   ///< Copia en RAM de la EEPROM

static const char *const PINES[NUM_USUARIOS] = {"1234", "2345", "3456"}; ///< Claves iniciales
static const uint8_t ROL_INICIAL[NUM_USUARIOS] = {0, 2, 3}; ///< Gerente, operario y seguridad

/** @return Suma de control de los usuarios guardados. */
static uint8_t sumaControl() {
  const uint8_t *p = reinterpret_cast<const uint8_t *>(mem.u);
  uint8_t s = 0x5A;
  for (size_t i = 0; i < sizeof(mem.u); i++) s = (uint8_t)(s * 31 + p[i]);
  return s;
}

void usuariosGuardar() {
  mem.firma = FIRMA;
  mem.suma = sumaControl();
  EEPROM.put(0, mem);
}

Usuario &usuario(uint8_t i) { return mem.u[i]; }
const char *pinInicial(uint8_t i) { return PINES[i]; }

bool usuarioAsignarTarjeta(uint8_t i, const uint8_t *uid, uint8_t len, bool forzarCambio) {
  int8_t dueno = usuarioPorUid(uid, len);
  if (dueno >= 0 && dueno != i) return false;
  Usuario &u = mem.u[i];
  u.uidLen = len;
  memset(u.uid, 0, sizeof(u.uid));
  memcpy(u.uid, uid, len);
  u.activo = 1;
  u.usos = forzarCambio ? USOS_PARA_CAMBIO - 1 : 0;
  strcpy(u.pin, PINES[i]);
  memset(u.historial, 0, sizeof(u.historial));
  usuariosGuardar();
  return true;
}

bool usuariosIniciar() {
  EEPROM.get(0, mem);
  bool valida = mem.firma == FIRMA && mem.suma == sumaControl() && !BORRAR_EEPROM;
  if (valida) {   // bastan las dos primeras tarjetas; la tercera se asigna desde ADMIN
    for (uint8_t i = 0; i < NUM_USUARIOS - 1; i++)
      if (mem.u[i].uidLen == 0) return false;
    return true;
  }

  memset(&mem, 0, sizeof(mem));
  for (uint8_t i = 0; i < NUM_USUARIOS; i++) mem.u[i].rol = ROL_INICIAL[i];
#if SIMULACION_WOKWI
  // Tarjetas predefinidas del lector simulado: azul, verde y amarilla
  const uint8_t uids[NUM_USUARIOS][4] = {
    {0x01, 0x02, 0x03, 0x04}, {0x11, 0x22, 0x33, 0x44}, {0x55, 0x66, 0x77, 0x88}};
  for (uint8_t i = 0; i < NUM_USUARIOS; i++) usuarioAsignarTarjeta(i, uids[i], 4, false);
  return true;
#else
  return false;   // en fisico se registran las tarjetas reales
#endif
}

int8_t usuarioPorUid(const uint8_t *uid, uint8_t len) {
  for (uint8_t i = 0; i < NUM_USUARIOS; i++)
    if (mem.u[i].uidLen == len && len > 0 && memcmp(mem.u[i].uid, uid, len) == 0) return i;
  return -1;
}

bool usuarioEnHorario(uint8_t i, unsigned int minutos) {
  const Rol &r = ROLES[mem.u[i].rol];
  return minutos >= r.desde && minutos < r.hasta;
}

bool usuarioCambiarPin(uint8_t i, const char *nuevo) {
  Usuario &u = mem.u[i];
  if (strcmp(u.pin, nuevo) == 0) return false;
  for (uint8_t h = 0; h < HISTORIAL; h++)
    if (strcmp(u.historial[h], nuevo) == 0) return false;
  for (uint8_t h = HISTORIAL - 1; h > 0; h--) strcpy(u.historial[h], u.historial[h - 1]);
  strcpy(u.historial[0], u.pin);
  strcpy(u.pin, nuevo);
  u.usos = 0;
  usuariosGuardar();
  return true;
}
