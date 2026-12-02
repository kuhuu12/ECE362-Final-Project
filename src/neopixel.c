#include "neopixel.h"
#include "ws2812.pio.h"

#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#define NEOPIXEL_PIO pio0

#define STATE_MACHINE 0

static uint32_t pixels[NUM_LEDS];

// Convert RGB values into the GRB format used by NeoPixels
static uint32_t rgb_to_grb(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)g << 16) |
           ((uint32_t)r << 8) |
           (uint32_t)b;
}

// Initialize the NeoPixel strand
void neopixel_init(void) {
    PIO pio = NEOPIXEL_PIO;
    uint sm = STATE_MACHINE;

    uint offset = pio_add_program(pio, &ws2812_program);

    pio_gpio_init(pio, NEOPIXEL_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, NEOPIXEL_PIN, 1, true);

    pio_sm_config c = ws2812_program_get_default_config(offset);

    sm_config_set_sideset_pins(&c, NEOPIXEL_PIN);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    float div = (float)clock_get_hz(clk_sys) / (800000.0f * 10.0f);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

    neopixel_clear();
}

// Change one LED's color
void neopixel_set_pixel(int index, uint8_t r, uint8_t g, uint8_t b) {
    if (index < 0 || index >= NUM_LEDS) {
        return;
    }

    pixels[index] = rgb_to_grb(r, g, b);
}

// Send the stored colors to all 20 LEDs
void neopixel_show(void) {
    for (int i = 0; i < NUM_LEDS; i++) {
        pio_sm_put_blocking(NEOPIXEL_PIO, STATE_MACHINE, pixels[i] << 8);
    }

    // Wait for the final data word to finish transmitting,
    // then allow the NeoPixel reset/latch interval.
    while (!pio_sm_is_tx_fifo_empty(NEOPIXEL_PIO, STATE_MACHINE)) {
        tight_loop_contents();
    }

    sleep_us(100);
}

// Turn off every LED
void neopixel_clear(void) {
    for (int i = 0; i < NUM_LEDS; i++) {
        neopixel_set_pixel(i, 0, 0, 0);
    }

    neopixel_show();
}

// Show the score: one LED per point, green normally and yellow at HIGH_SCORE
void neopixel_score(int score) {
    bool high = (score >= HIGH_SCORE);

    for (int i = 0; i < NUM_LEDS; i++) {
        if (i < score) {
            neopixel_set_pixel(i, high ? 50 : 0, 50, 0);
        } else {
            neopixel_set_pixel(i, 0, 0, 0);
        }
    }

    neopixel_show();
}

// Solid red when the player loses (main clears it when a new game starts)
void neopixel_game_over(void) {
    for (int i = 0; i < NUM_LEDS; i++) {
        neopixel_set_pixel(i, 50, 0, 0);
    }

    neopixel_show();
}