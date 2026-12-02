#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "input.h"
#include "pins.h"

#define CAL_SAMPLES   32      // readings averaged to find the stick's center
#define DEADZONE      150.0f  // ADC counts around center treated as "not moving"
#define FILTER_ALPHA  0.3f    // smoothing: smaller = smoother but slower

static float center_x, center_y;   // calibrated rest position
static float filt_x, filt_y;       // smoothed raw readings
static float out_x, out_y;         // final -1.0 .. +1.0 values
static bool button_prev = false;
static bool button_edge = false;

static float read_adc(uint channel) {
    adc_select_input(channel);
    return (float)adc_read();
}

// Turn a smoothed reading into -1.0 .. +1.0, ignoring the deadzone around center
static float normalize(float value, float center) {
    float d = value - center;
    float range;

    if (d > DEADZONE) {
        d -= DEADZONE;
        range = (4095.0f - center) - DEADZONE;
    } else if (d < -DEADZONE) {
        d += DEADZONE;
        range = center - DEADZONE;
    } else {
        return 0.0f;
    }

    float n = d / range;
    if (n > 1.0f)  n = 1.0f;
    if (n < -1.0f) n = -1.0f;
    return n;
}

void input_init(void) {
    // Joystick axes
    adc_init();
    adc_gpio_init(JOYSTICK_X_PIN);
    adc_gpio_init(JOYSTICK_Y_PIN);

    // Joystick button and restart button (active low)
    gpio_init(JOYSTICK_SEL_PIN);
    gpio_set_dir(JOYSTICK_SEL_PIN, GPIO_IN);
    gpio_pull_up(JOYSTICK_SEL_PIN);

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    // Calibrate: average readings with the stick at rest
    float sum_x = 0.0f, sum_y = 0.0f;
    for (int i = 0; i < CAL_SAMPLES; i++) {
        sum_x += read_adc(JOYSTICK_X_ADC);
        sum_y += read_adc(JOYSTICK_Y_ADC);
        sleep_ms(5);
    }
    center_x = sum_x / CAL_SAMPLES;
    center_y = sum_y / CAL_SAMPLES;

    filt_x = center_x;
    filt_y = center_y;
}

void input_update(void) {
    // Low-pass filter (exponential moving average)
    filt_x += FILTER_ALPHA * (read_adc(JOYSTICK_X_ADC) - filt_x);
    filt_y += FILTER_ALPHA * (read_adc(JOYSTICK_Y_ADC) - filt_y);

    out_x = normalize(filt_x, center_x);
    out_y = normalize(filt_y, center_y);

    if (JOYSTICK_INVERT_X) out_x = -out_x;
    if (JOYSTICK_INVERT_Y) out_y = -out_y;

    // Report a button press only once per press
    bool pressed = (gpio_get(JOYSTICK_SEL_PIN) == 0) ||
                   (gpio_get(BUTTON_PIN) == 0);
    button_edge = pressed && !button_prev;
    button_prev = pressed;
}

float input_get_x(void) { return out_x; }
float input_get_y(void) { return out_y; }
bool input_restart_pressed(void) { return button_edge; }