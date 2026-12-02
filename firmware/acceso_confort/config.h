/**
 * @file config.h
 * @brief Pines, tiempos y opciones de hardware. Es el unico archivo que cambia
 *        entre la simulacion y el montaje fisico.
 */
#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>

/** 1 = simulacion en Wokwi, 0 = montaje fisico. */
#define SIMULACION_WOKWI 0
/** Poner en 1, cargar una vez y volver a 0 para borrar los usuarios guardados. */
#define BORRAR_EEPROM 0
/** 1 solo cuando se identifique el sensor analogico de temperatura (radiante). */
#define USAR_NTC 0

#if SIMULACION_WOKWI
  #define TIPO_DHT       DHT22   ///< Wokwi no incluye el DHT11
  #define RELE_NIVEL_ON  HIGH
  #define HALL_PUERTA_CERRADA LOW ///< Iman presente = puerta cerrada
  #define HALL_ANALOGICO 0        ///< El chip simulado es digital
#else
  #define TIPO_DHT       DHT11   ///< Sensor real del curso
  #define RELE_NIVEL_ON  HIGH    ///< Modulo HW-482
  #define HALL_PUERTA_CERRADA LOW ///< Solo se usa si HALL_ANALOGICO es 0
  #define HALL_ANALOGICO 1        ///< Modulo HW-509 leido por su salida AO
#endif

#define RGB_ANODO_COMUN  0       ///< Verificar con el modulo RGB real
#define LUZ_INVERTIDA    1       ///< 1: la lectura sube cuando hay menos luz

/// @name Pines
/// @{
const uint8_t PIN_LCD_RS = 12;  ///< LCD: seleccion de registro
const uint8_t PIN_LCD_E  = 11;  ///< LCD: habilitacion
const uint8_t PIN_LCD_D4 = 5;   ///< LCD: dato 4
const uint8_t PIN_LCD_D5 = 4;   ///< LCD: dato 5
const uint8_t PIN_LCD_D6 = 3;   ///< LCD: dato 6
const uint8_t PIN_LCD_D7 = 2;   ///< LCD: dato 7
const uint8_t PIN_FILAS[4]    = {23, 25, 27, 29};  ///< Teclado: filas 1 a 4
const uint8_t PIN_COLUMNAS[4] = {31, 33, 35, 37};  ///< Teclado: columnas 1 a 4
const uint8_t PIN_RFID_SS  = 53;  ///< RC522: SDA/SS (SPI: SCK 52, MOSI 51, MISO 50)
const uint8_t PIN_RFID_RST = 49;  ///< RC522: reinicio
const uint8_t PIN_RGB_R = 7;      ///< LED RGB: rojo (con 220 ohm)
const uint8_t PIN_RGB_G = 6;      ///< LED RGB: verde (con 220 ohm)
const uint8_t PIN_RGB_B = 13;     ///< LED RGB: azul (con 220 ohm)
const uint8_t PIN_BUZZER = 8;     ///< Buzzer activo por modulo
const uint8_t PIN_RELE = 41;      ///< Rele del ventilador
const uint8_t PIN_HALL = 43;      ///< Hall digital (solo simulacion)
const uint8_t PIN_HALL_AO = A1;   ///< Hall analogico (montaje fisico)
const int HALL_REPOSO = 524;     ///< Lectura sin iman, medida en el montaje
const int HALL_UMBRAL_CERRADA = 80; ///< Cambio minimo para dar puerta cerrada
const int HALL_UMBRAL_ABIERTA = 40; ///< Cambio maximo para dar puerta abierta
const uint8_t PIN_DHT  = 47;      ///< Datos del DHT11
const uint8_t PIN_LUZ  = A0;      ///< Sensor de luz analogico
const uint8_t PIN_NTC  = A2;      ///< Reservado: sensor analogico de temperatura
/// @}

/// @name Tiempos en milisegundos
/// @{
const unsigned long T_APERTURA   = 8000;   ///< Tiempo con la cerradura habilitada (OPEN)
const unsigned long T_ERROR      = 2500;   ///< Duracion del estado ERR
const unsigned long T_BLOQUEO    = 30000;  ///< Bloqueo tras agotar los intentos
const unsigned long T_ALARMA     = 15000;  ///< Duracion minima de la alarma de intrusion
const unsigned long T_PIN        = 15000;  ///< Tiempo para escribir la clave
const unsigned long T_PIN_NUEVO  = 30000;  ///< Tiempo para definir la clave nueva
const unsigned long T_ADMIN      = 20000;  ///< Inactividad maxima en el menu de administrador
const unsigned long T_SALIDA     = 10000;  ///< Ventana para registrar una salida (tecla B)
const unsigned long T_MIN_RELE   = 10000; ///< Anti-oscilacion del ventilador
/// @}

const uint8_t MAX_INTENTOS = 3;       ///< Fallos permitidos antes del bloqueo
const uint8_t USOS_PARA_CAMBIO = 4;   ///< Usos de una clave antes de exigir cambio
const uint8_t PIN_MIN = 4;            ///< Digitos minimos de la clave
const uint8_t PIN_MAX = 6;            ///< Digitos maximos de la clave
#endif
