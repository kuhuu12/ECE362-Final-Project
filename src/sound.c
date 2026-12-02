#include <math.h>
#include <stddef.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/irq.h"
#include "hardware/clocks.h"
#include "sound.h"
#include "pins.h"

#define RATE 20000   // PWM wrap interrupt rate = audio sample rate (Hz)
#define N    1000    // wavetable length

// One note: frequency in Hz (0 = silence) and duration in ms. ms == 0 ends a sequence.
typedef struct {
    uint16_t freq;
    uint16_t ms;
} Note;

static const Note score_sound[]     = { {880, 70}, {1320, 110}, {0, 0} };
static const Note game_over_sound[] = { {700, 150}, {550, 150}, {400, 150}, {250, 300}, {0, 0} };

static int16_t wavetable[N];            // one sine cycle, -16383 .. +16383
static uint slice, chan;
static uint32_t period;                 // PWM wrap value
static volatile uint32_t step = 0;      // phase step per sample (16.16 fixed point), 0 = silent
static uint32_t offset = 0;             // phase accumulator (16.16 fixed point)

static const Note *current = NULL;      // note being played, NULL when idle
static absolute_time_t note_end;

// Runs 20,000 times per second: output the next sample of the sine wave
static void __not_in_flash_func(pwm_audio_handler)(void) {
    pwm_clear_irq(slice);

    if (step == 0) {
        pwm_set_chan_level(slice, chan, 0);
        return;
    }

    offset += step;
    if (offset >= ((uint32_t)N << 16)) {
        offset -= ((uint32_t)N << 16);
    }

    int32_t samp = wavetable[offset >> 16];
    int32_t level = (int32_t)(period / 2) + (samp * (int32_t)period) / 65536;
    pwm_set_chan_level(slice, chan, (uint16_t)level);
}

static void set_freq(float f) {
    if (f <= 0.0f) {
        step = 0;
    } else {
        step = (uint32_t)(f * N / RATE * 65536.0f);
    }
}

static void start_note(void) {
    set_freq(current->freq);
    note_end = make_timeout_time_ms(current->ms);
}

static void play(const Note *sequence) {
    current = sequence;
    start_note();
}

void sound_init(void) {
    for (int i = 0; i < N; i++) {
        wavetable[i] = (int16_t)(16383.0f * sinf(2.0f * 3.14159265f * i / N));
    }

    gpio_set_function(AUDIO_PIN, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(AUDIO_PIN);
    chan = pwm_gpio_to_channel(AUDIO_PIN);

    // Counter runs at the system clock; wrap once every 1/RATE seconds
    period = clock_get_hz(clk_sys) / RATE - 1;
    pwm_set_clkdiv(slice, 1.0f);
    pwm_set_wrap(slice, period);
    pwm_set_chan_level(slice, chan, 0);

    pwm_clear_irq(slice);
    pwm_set_irq0_enabled(slice, true);
    irq_set_exclusive_handler(PWM_IRQ_WRAP_0, pwm_audio_handler);
    irq_set_enabled(PWM_IRQ_WRAP_0, true);

    pwm_set_enabled(slice, true);
}

void sound_score(void)     { play(score_sound); }
void sound_game_over(void) { play(game_over_sound); }

void sound_update(void) {
    if (current == NULL || !time_reached(note_end)) {
        return;
    }

    current++;
    if (current->ms == 0) {      // end of the sequence
        current = NULL;
        set_freq(0.0f);
    } else {
        start_note();
    }
}