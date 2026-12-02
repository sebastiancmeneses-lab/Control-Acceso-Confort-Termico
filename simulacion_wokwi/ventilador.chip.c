// Ventilador de dos cables: gira en pantalla cuando el pin MAS recibe 5 V.
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef struct {
  pin_t mas;
  buffer_t fb;
  float angulo;
  int encendido;
} chip_state_t;

static void dibujar(chip_state_t *chip) {
  static uint32_t img[64 * 64];
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 64; x++) {
      float dx = x - 32, dy = y - 32;
      float r = sqrtf(dx * dx + dy * dy);
      uint32_t c = 0xff202020;  // formato ABGR
      if (r < 29 && cosf(3 * (atan2f(dy, dx) - chip->angulo)) > 0.4f)
        c = chip->encendido ? 0xff40c040 : 0xff808080;
      if (r < 7) c = 0xffc0c0c0;
      img[y * 64 + x] = c;
    }
  }
  buffer_write(chip->fb, 0, (uint8_t *)img, sizeof(img));
}

static void tic(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  int on = pin_read(chip->mas) == HIGH;
  if (on != chip->encendido) printf("Ventilador %s\n", on ? "ON" : "OFF");
  else if (!on) return;
  chip->encendido = on;
  if (on) chip->angulo += 0.35f;
  dibujar(chip);
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  uint32_t w, h;
  chip->mas = pin_init("MAS", INPUT_PULLDOWN);
  chip->fb = framebuffer_init(&w, &h);
  chip->angulo = 0;
  chip->encendido = 0;
  dibujar(chip);
  const timer_config_t cfg = { .callback = tic, .user_data = chip };
  timer_t t = timer_init(&cfg);
  timer_start(t, 60000, true);
}
