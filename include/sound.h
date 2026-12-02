#ifndef SOUND_H
#define SOUND_H

// Sets up PWM audio on AUDIO_PIN.
void sound_init(void);

// Start a sound effect (returns immediately; the sound plays in the background).
void sound_score(void);      // rising "ding" when a pipe is passed
void sound_game_over(void);  // descending tones on a crash

// Call once per game frame to step through the notes of the current sound.
void sound_update(void);

#endif