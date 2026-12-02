#include <stdbool.h>
#include "pico/stdlib.h"
#include "tft.h"
#include "input.h"
#include "sound.h"
#include "game.h"
#include "neopixel.h"

static void start_new_game(void) {
    reset_game();
    neopixel_clear();
    draw_game();
}

int main(void) {
    // Initialize standard I/O
    stdio_init_all();

    // Display (SPI1)
    init_gpio();
    init_spi();
    init_tft();

    // NeoPixel LEDs (PIO)
    neopixel_init();

    // Joystick (ADC) - keep the stick centered while it calibrates
    input_init();

    // Speaker (PWM)
    sound_init();

    start_new_game();

    int last_score = 0;

    // Main game loop
    while (true) {

        // Read and filter the joystick / buttons
        input_update();

        if (!game_over) {

            // Update bird, pipes, collisions and screen
            update_game_frame();

            if (game_over) {
                // Just crashed: descending tone, red LEDs, red screen
                sound_game_over();
                neopixel_game_over();
                show_game_over();

            } else if (score != last_score) {
                // Passed a pipe: rising tone and update the LED bar
                sound_score();
                neopixel_score(score);
                last_score = score;
            }

        } else if (input_restart_pressed()) {
            start_new_game();
            last_score = 0;
        }

        // Step through the notes of the current sound
        sound_update();

        // Target approximately 50 FPS
        sleep_ms(20);
    }
}