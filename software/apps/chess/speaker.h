// Inspiration taken from Lab 5 - Audio and Servo

#pragma once
#include <stdint.h>
#include <stdbool.h>

// Initialize the PWM speaker module
void speaker_init(void);

// Boot tune
void speaker_play_startup(void);

// Move feedback tones
void speaker_play_good_move(void);
void speaker_play_meh_move(void);
void speaker_play_bad_move(void);
void speaker_play_zugzwang(void);

// Game over tones
void speaker_play_game_over_white(void);
void speaker_play_game_over_black(void);

// Button B suggested-move cue
void speaker_play_suggestion_cue(void);