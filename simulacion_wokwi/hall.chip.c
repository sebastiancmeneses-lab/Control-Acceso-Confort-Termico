// Sensor Hall digital de puerta: OUT = LOW cuando hay iman (puerta cerrada).
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  pin_t out;
  uint32_t iman;
  uint32_t anterior;
} chip_state_t;

static void revisar(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  uint32_t iman = attr_read(chip->iman);
  if (iman == chip->anterior) return;
  chip->anterior = iman;
  pin_write(chip->out, iman ? LOW : HIGH);
  printf("Puerta %s\n", iman ? "CERRADA" : "ABIERTA");
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  chip->out = pin_init("OUT", OUTPUT_LOW);
  chip->iman = attr_init("iman", 1);
  chip->anterior = 2;
  const timer_config_t cfg = { .callback = revisar, .user_data = chip };
  timer_t t = timer_init(&cfg);
  timer_start(t, 20000, true);
}
