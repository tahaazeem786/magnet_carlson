// Inspiration taken from Lab1 - MMIO and Interrupts

#include "buttons.h"

#include <stdio.h>
#include "nrfx_gpiote.h"
#include "nrf_delay.h"
#include "microbit_v2.h"

// Track whether each button has been pressed.
static volatile bool button_a_pressed = false;
static volatile bool button_b_pressed = false;

// GPIOTE callback for buttons
static void button_gpio_handler(nrfx_gpiote_pin_t pin, nrf_gpiote_polarity_t _unused) {
    if (pin == BTN_A) {
        button_a_pressed = true;
    }
    else if (pin == BTN_B) {
        button_b_pressed = true;
    }
}

// Initialize buttons using NRFX GPIOTE interrupts
void buttons_init(void) {

    nrfx_gpiote_init();

    // Configure button input as low-to-high edge detection
    nrfx_gpiote_in_config_t config = NRFX_GPIOTE_CONFIG_IN_SENSE_LOTOHI(true);

    // Initialize BTN_A
    nrfx_gpiote_in_init(BTN_A, &config, button_gpio_handler);
    nrfx_gpiote_in_event_enable(BTN_A, true);

    // Initialize BTN_B
    nrfx_gpiote_in_init(BTN_B, &config, button_gpio_handler);
    nrfx_gpiote_in_event_enable(BTN_B, true);

    // Initial states
    button_a_pressed = false;
    button_b_pressed = false;
}

// Return and clear the pressed state
bool buttons_get_and_clear(Button button) {
    if (button == BUTTON_A) {
        bool was_pressed = button_a_pressed;
        button_a_pressed = false;
        nrf_delay_ms(300); // Debouncing Delay
        return was_pressed;
    }
    else if (button == BUTTON_B) {
        bool was_pressed = button_b_pressed;
        button_b_pressed = false;
        nrf_delay_ms(300); // Debouncing Delay
        return was_pressed;
    }

    return false;
}