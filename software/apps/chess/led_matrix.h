// Inspiration taken from Lab 3 - LED Matrix (CE346)

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Faces for move rating
typedef enum {
    LED_FACE_GOOD,
    LED_FACE_MEH,
    LED_FACE_BAD,
    LED_FACE_ZUGZWANG,
    LED_FACE_CROSS,
    LED_FACE_EXCLAMATION,
} led_face_t;

// Initialize LED matrix hardware + refresh timer
void led_matrix_init(void);

// Clears the physical LED matrix
void led_matrix_clear(void);

// Scroll ASCII text smoothly in marquee style
void led_matrix_scroll_text(const char *text);

// Display 4×4 Octopawn board on 5×5 LED matrix
void led_matrix_show_octopawn_board(uint8_t board[4][4]);

// Show a facial expression for feedback
void led_matrix_show_face(led_face_t face);