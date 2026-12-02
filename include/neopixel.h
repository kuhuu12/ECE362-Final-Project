#ifndef NEOPIXEL_H
#define NEOPIXEL_H

#include <stdint.h>

#define NUM_LEDS 20
#define NEOPIXEL_PIN 16
#define HIGH_SCORE 10   // score at which the LEDs turn yellow

void neopixel_init(void);
void neopixel_set_pixel(int index, uint8_t r, uint8_t g, uint8_t b);
void neopixel_show(void);
void neopixel_clear(void);
void neopixel_score(int score);
void neopixel_game_over(void);

#endif
