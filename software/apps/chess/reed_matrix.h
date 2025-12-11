// Inspiration taken from Lab 4 - Breadboarding + Capacitive Touch

#pragma once

#include <stdint.h>
#include <stdbool.h>

// Matrix size (I'm defining it here so it's easy to change later)
#define MATRIX_ROWS 4
#define MATRIX_COLS 4

// Initialize row + column GPIOs
void reed_matrix_init(void);

// Scan the matrix and write results into out[row][col]
// 1 -> reed closed (a piece is there)
// 0 -> reed open (empty)
void reed_matrix_scan(uint8_t out[MATRIX_ROWS][MATRIX_COLS]);

// Prints the contents of a matrix
void reed_matrix_print(uint8_t matrix[MATRIX_ROWS][MATRIX_COLS]);

// Returns true if matricies a and b are equal; false otherwise
bool reed_matrix_equal(uint8_t a[MATRIX_ROWS][MATRIX_COLS], uint8_t b[MATRIX_ROWS][MATRIX_COLS]);

// Copy source matrix to destination matrix
void reed_matrix_copy(uint8_t destination[MATRIX_ROWS][MATRIX_COLS], uint8_t source[MATRIX_ROWS][MATRIX_COLS]);