// Inspiration taken from Lab1 - MMIO and Interrupts

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BUTTON_A,
    BUTTON_B
} Button;

// Initialize button hardware (GPIOTE interrupts)
void buttons_init(void);

// Return true if the given button was pressed since last call and clears the pressed variable.
bool buttons_get_and_clear(Button button);