/**
 * @file ambiente.cpp
 * @brief PMV estimado y ventilacion personalizada por perfil y ocupacion.
 *
 * El PMV de control se calcula con aire en calma (0,1 m/s): representa la
 * necesidad de ventilar y no cambia al encender el ventilador, lo que evita
 * que el propio actuador provoque oscilaciones.
 */
#include "ambiente.h"
#include <DHT.h>
#include "config.h"
#include "pmv.h"
#include "reloj.h"
#include "usuarios.h"

static DHT dht(PIN_DHT, TIPO_DHT);   ///< Sensor de temperatura y humedad
static Ambiente amb = {0, 0, 0, 0, 0, 0, false, false};  ///< Estado ambiental actual
static bool dentro[NUM_USUARIOS] = {false, false, false}; ///< Presencia por usuario
static Temporizador minimoRele;      ///< Tiempo minimo entre cambios del rele
static uint8_t fallosDht = 0;        ///< Lecturas consecutivas fallidas del DHT

/** @brief Activa o desactiva el rele respetando la polaridad del modulo. */
static void rele(bool encender) {
  amb.ventilador = encender;
  digitalWrite(PIN_RELE, encender ? RELE_NIVEL_ON : !RELE_NIVEL_ON);
}

void ambienteIniciar() {
  digitalWrite(PIN_RELE, !RELE_NIVEL_ON); // fijar nivel antes de habilitar la salida
  pinMode(PIN_RELE, OUTPUT);
  dht.begin();
}

void ambienteLeerDht() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    if (fallosDht < 3) fallosDht++;
    if (fallosDht >= 3) amb.valido = false;
    return;
  }
  fallosDht = 0;
  amb.temperatura = t;
  amb.humedad = h;
  amb.valido = true;
}

void ambienteLeerAnalogos() {
  int crudo = analogRead(PIN_LUZ);
#if LUZ_INVERTIDA
  crudo = 1023 - crudo;
#endif
  amb.luz = (uint32_t)crudo * 100 / 1023;
#if USAR_NTC
  // Formula para NTC de 10k, beta 3950, con la polaridad del modulo de Wokwi
  int v = constrain(analogRead(PIN_NTC), 1, 1022);
  amb.radiante = 1.0 / (log(1.0 / (1023.0 / v - 1.0)) / 3950.0 + 1.0 / 298.15) - 273.15;
#endif
}

void ambientePresencia(uint8_t i, bool esta) { dentro[i] = esta; }
const Ambiente &ambiente() { return amb; }

void ambienteControlar() {
  amb.ocupantes = 0;
  for (uint8_t i = 0; i < NUM_USUARIOS; i++) amb.ocupantes += dentro[i];

  if (!amb.valido) {           // sin datos fiables: actuador apagado
    rele(false);
    return;
  }
  float tr = USAR_NTC ? amb.radiante : amb.temperatura;

  // Con ocupantes manda el perfil con mayor exceso sobre su umbral
  float pmv = 0, umbral = 0, exceso = -100;
  for (uint8_t i = 0; i < NUM_USUARIOS; i++) {
    if (!dentro[i]) continue;
    const Rol &r = ROLES[usuario(i).rol];
    float p = calcularPmv(amb.temperatura, tr, 0.1f, amb.humedad, r.met, r.clo);
    float u = r.umbralPmv - 0.1f * (amb.ocupantes - 1);
    if (p - u > exceso) { exceso = p - u; pmv = p; umbral = u; }
  }
  if (amb.ocupantes == 0) {    // oficina vacia: ahorro, umbral mas alto
    pmv = calcularPmv(amb.temperatura, tr, 0.1f, amb.humedad, 1.2f, 0.7f);
    umbral = 1.0f;
  }
  amb.pmv = pmv;

  bool quiere = amb.ventilador ? pmv > umbral - 0.3f : pmv >= umbral; // histeresis
  if (quiere != amb.ventilador && minimoRele.vencido()) {
    rele(quiere);
    minimoRele.iniciar(T_MIN_RELE);
  }
}
