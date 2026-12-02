#ifndef PINS_H
#define PINS_H

// TFT display (SPI1)
#define TFT_CS   9
#define TFT_SCK  10
#define TFT_MOSI 11
#define TFT_DC   12
#define TFT_RST  13

// Push button (active low) - also restarts the game
#define BUTTON_PIN 21

// Joystick (ADC channel = GPIO - 40 on the RP2350B)
#define JOYSTICK_X_PIN   44   // ADC channel 4
#define JOYSTICK_Y_PIN   45   // ADC channel 5
#define JOYSTICK_X_ADC   4
#define JOYSTICK_Y_ADC   5
#define JOYSTICK_SEL_PIN 3    // joystick push button (active low)

// Set to 1 if pushing the stick the wrong way moves the bird / speed backwards
#define JOYSTICK_INVERT_X 0
#define JOYSTICK_INVERT_Y 0

// Speaker (PWM)
#define AUDIO_PIN 36

#endif