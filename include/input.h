#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

// Sets up the joystick ADC and buttons, then calibrates the stick's
// center position. Keep the stick untouched while this runs.
void input_init(void);

// Reads and filters the joystick. Call once per game frame.
void input_update(void);

// Filtered stick position, -1.0 to +1.0 (0.0 inside the deadzone).
// Y: +1.0 = pushed up.  X: +1.0 = pushed right.
float input_get_x(void);
float input_get_y(void);

// True for one frame when the restart button or joystick button is pressed.
bool input_restart_pressed(void);

#endif