/** @file interfaz.cpp @brief Salidas hacia el usuario. */
#include "interfaz.h"
#include <LiquidCrystal.h>
#include "config.h"

static LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_E, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7); ///< Pantalla 16x2
static char pantalla[2][17];        ///< Texto que ya esta en la LCD
static Senal actual = SENAL_REPOSO; ///< Patron activo
static unsigned long inicioSenal = 0; ///< Instante en que empezo el patron
static unsigned int frecuencia = 0; ///< Tono que suena ahora (0 = silencio)

void interfazIniciar() {
  lcd.begin(16, 2);
  pinMode(PIN_RGB_R, OUTPUT);
  pinMode(PIN_RGB_G, OUTPUT);
  pinMode(PIN_RGB_B, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
}

void interfazLinea(uint8_t fila, const char *texto) {
  char linea[17];
  snprintf(linea, sizeof(linea), "%-16s", texto);
  if (strcmp(linea, pantalla[fila]) == 0) return;
  strcpy(pantalla[fila], linea);
  lcd.setCursor(0, fila);
  lcd.print(linea);
}

void interfazSenal(Senal s) {
  actual = s;
  inicioSenal = millis();
  interfazActualizarSenales();
}

/** @brief Fija el color del LED RGB (0 a 255 por canal). */
static void color(uint8_t r, uint8_t g, uint8_t b) {
#if RGB_ANODO_COMUN
  r = 255 - r; g = 255 - g; b = 255 - b;
#endif
  analogWrite(PIN_RGB_R, r);
  analogWrite(PIN_RGB_G, g);
  analogWrite(PIN_RGB_B, b);
}

/** @brief Emite un tono con tone() o lo detiene con 0; evita reiniciarlo si no cambia. */
static void sonido(unsigned int hz) {
  if (hz == frecuencia) return;
  frecuencia = hz;
  if (hz) tone(PIN_BUZZER, hz);
  else noTone(PIN_BUZZER);
}

void interfazActualizarSenales() {
  unsigned long t = millis() - inicioSenal;
  switch (actual) {
    case SENAL_REPOSO: color(0, 0, 80);    sonido(0); break;
    case SENAL_ESPERA: color(255, 120, 0); sonido(t < 80 ? 1500 : 0); break;
    case SENAL_ACCESO: color(0, 255, 0);   sonido(t < 600 ? 2000 : 0); break;
    case SENAL_ERROR:  color(255, 0, 0);   sonido(t < 400 ? 300 : 0); break;
    case SENAL_BLOQUEO:
      color(255, 0, 0);
      sonido(t % 1000 < 200 ? 500 : 0);
      break;
    case SENAL_ALARMA:
      color(t % 400 < 200 ? 255 : 0, 0, 0);
      sonido(t % 400 < 200 ? 2500 : 1200);
      break;
    case SENAL_ADMIN:  color(180, 0, 255); sonido(0); break;
  }
}
