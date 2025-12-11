// Inspiration taken from Lab 4 - Breadboarding + Capacitive Touch

#include <stdio.h>
#include "reed_matrix.h"
#include "sx1509.h"

// Mapping from (row, col) -> SX1509 IO pin
// Row 0 (top):    12, 13, 14, 15
// Row 1:          8,  9,  10, 11
// Row 2:          4,  5,  6,  7
// Row 3 (bottom): 0,  1,  2,  3
static const uint8_t PIN_FOR_CELL[MATRIX_ROWS][MATRIX_COLS] = {
    {12, 13, 14, 15}, // Row 0
    {8,  9,  10, 11}, // Row 1
    {4,  5,  6,  7},  // Row 2
    {0,  1,  2,  3}   // Row 3
};

void reed_matrix_init(void) {
    // Empty
}

void reed_matrix_scan(uint8_t out[MATRIX_ROWS][MATRIX_COLS]) {
    uint16_t gpio_state = 0;
    bool success = sx1509_read_gpio(&gpio_state);

    if (!success) {
        for (int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
            for (int col_index = 0; col_index < MATRIX_COLS; col_index++) {
                out[row_index][col_index] = 0;
            }
        }
        return;
    }

    // IO pulled high = reed open = no piece = 0
    // IO pulled low = reed closed = piece = 1
    for (int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        for (int col_index = 0; col_index < MATRIX_COLS; col_index++) {
            uint8_t pin = PIN_FOR_CELL[row_index][col_index];
            bool pin_level_high = (gpio_state & (1u << pin)) != 0;
            out[row_index][col_index] = pin_level_high ? 0 : 1;
        }
    }
}

// Prints the contents of a matrix
void reed_matrix_print(uint8_t matrix[MATRIX_ROWS][MATRIX_COLS]) {
    printf("Board (physical 1/0):\n");
    for (int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        printf("[ ");
        for (int col_index = 0; col_index < MATRIX_COLS; col_index++) {
            printf("%d ", matrix[row_index][col_index]);
        }
        printf("]\n");
    }
    printf("\n");
}

// Returns true if matrices a and b are equal; false otherwise
bool reed_matrix_equal(uint8_t a[MATRIX_ROWS][MATRIX_COLS], uint8_t b[MATRIX_ROWS][MATRIX_COLS]) {
    for (int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        for (int col_index = 0; col_index < MATRIX_COLS; col_index++) {
            if (a[row_index][col_index] != b[row_index][col_index]) {
                return false;
            }
        }
    }
    return true;
}

// Copy source matrix to destination matrix
void reed_matrix_copy(uint8_t destination[MATRIX_ROWS][MATRIX_COLS], uint8_t source[MATRIX_ROWS][MATRIX_COLS]) {
    for (int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        for (int col_index = 0; col_index < MATRIX_COLS; col_index++) {
            destination[row_index][col_index] = source[row_index][col_index];
        }
    }
}