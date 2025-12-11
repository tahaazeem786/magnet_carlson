// Inspiration taken from Lab 3 - LED Matrix (CE346)

#include "led_matrix.h"
#include "font.h"
#include "microbit_v2.h"
#include "app_timer.h"
#include "nrf_gpio.h"
#include "nrf_delay.h"

bool led_states[5][5];

// Pins mapped into usable arrays
static uint32_t LED_ROWS[5] = {LED_ROW1, LED_ROW2, LED_ROW3, LED_ROW4, LED_ROW5};
static uint32_t LED_COLS[5] = {LED_COL1, LED_COL2, LED_COL3, LED_COL4, LED_COL5};

#define LED_SCROLL_SPEED_MS 125
#define CHAR_SPACING 1

// Clear all rows/columns
static void clear_matrix() {
    for(int i = 0; i < 5; i++){
        nrf_gpio_pin_clear(LED_ROWS[i]);
        nrf_gpio_pin_clear(LED_COLS[i]);
    }
}

void led_matrix_clear(void) {
    for(int row = 0; row < 5; row++){
        for(int col = 0; col < 5; col++){
            led_states[row][col] = false;
        }
    }
}

// Refresh state
static int refresh_row = 0;

static void update_state(void *unused) {
    clear_matrix();
    nrf_gpio_pin_set(LED_ROWS[refresh_row]);

    for(int col = 0; col < 5; col++){
        if(!led_states[refresh_row][col]) {
            nrf_gpio_pin_set(LED_COLS[col]);
        }
    }

    refresh_row = (refresh_row + 1) % 5;
}

APP_TIMER_DEF(refresh_timer);

void led_matrix_init(void) {
    for(int i = 0; i < 5; i++){
        nrf_gpio_pin_dir_set(LED_ROWS[i], NRF_GPIO_PIN_DIR_OUTPUT);
        nrf_gpio_pin_dir_set(LED_COLS[i], NRF_GPIO_PIN_DIR_OUTPUT);
    }

    clear_matrix();
    led_matrix_clear();

    app_timer_init();
    app_timer_create(&refresh_timer, APP_TIMER_MODE_REPEATED, update_state);
    app_timer_start(refresh_timer, APP_TIMER_TICKS(2), NULL);
}

// Marquee Text Scrolling
void led_matrix_scroll_text(const char *text) {

    int length = 0;
    while(text[length] != '\0') length++;

    int char_width = 5 + CHAR_SPACING;
    int total_cols = length * char_width;

    for(int scroll_x = total_cols + 5; scroll_x >= 0; scroll_x--) {

        // clear display buffer
        for(int row = 0; row < 5; row++) {
            for(int col = 0; col < 5; col++) {
                led_states[row][col] = false;
            }
        }

        // start drawing from the RIGHT side of the virtual strip
        int strip_x = 0;

        // draw characters in reverse order so text appears left-to-right
        for(int index = length - 1; index >= 0; index--) {
            unsigned char ch = (unsigned char)text[index];
            uint8_t *bitmap = font[ch];

            for(int col = 0; col < 5; col++) {
                for(int row = 0; row < 5; row++) {
                    bool on = (bitmap[col] >> (4 - row)) & 1;

                    int rotated_row = col; // 90 degree rotation (changed)
                    int rotated_col = row;

                    int world_x = rotated_col + strip_x;

                    int display_col = 4 - (world_x - scroll_x);

                    if(display_col >= 0 && display_col < 5) {
                        led_states[rotated_row][display_col] = on;
                    }
                }
            }

            strip_x += char_width;
        }

        nrf_delay_ms(LED_SCROLL_SPEED_MS);
    }

    // After scrolling, leave screen blank
    led_matrix_clear();
}

// Octopawn 4×4 Board Renderer
// Kept for debugging
void led_matrix_show_octopawn_board(uint8_t board[4][4]) {
    for(int row = 0; row < 5; row++) {
        for(int col = 0; col < 5; col++){
            led_states[row][col] = false;
        }
    }

    for(int row = 0; row < 4; row++) {
        for(int col = 0; col < 4; col++){
            if(board[row][col] == 1) {
                led_states[row][col] = true;
            }
        }
    }

    nrf_delay_ms(100);
}

// Shows face emotes
void led_matrix_show_face(led_face_t face) {
    static bool pattern[5][5];

    // Initialize blank
    for(int row = 0; row < 5; row++) {
        for(int col = 0; col < 5; col++) {
            pattern[row][col] = false;
        }
    }

    switch(face) {

        case LED_FACE_GOOD:
            pattern[1][1] = true;
            pattern[1][3] = true;
            pattern[3][0] = true;
            pattern[4][1] = true;
            pattern[4][2] = true;
            pattern[4][3] = true;
            pattern[3][4] = true;
            break;

        case LED_FACE_MEH:
            pattern[1][1] = true;
            pattern[1][3] = true;
            pattern[3][1] = true;
            pattern[3][2] = true;
            pattern[3][3] = true;
            break;

        case LED_FACE_BAD:
            pattern[1][1] = true;
            pattern[1][3] = true;
            pattern[4][0] = true;
            pattern[3][3] = true;
            pattern[3][2] = true;
            pattern[3][1] = true;
            pattern[4][4] = true;
            break;

        // Never used this
        case LED_FACE_ZUGZWANG:
            pattern[0][1] = true;
            pattern[0][3] = true;
            pattern[2][2] = true;
            pattern[3][1] = true;
            pattern[3][3] = true;
            pattern[4][2] = true;
            break;

        case LED_FACE_CROSS:
            pattern[0][0] = true;
            pattern[0][4] = true;
            pattern[1][1] = true;
            pattern[1][3] = true;
            pattern[2][2] = true;
            pattern[3][1] = true;
            pattern[3][3] = true;
            pattern[4][0] = true;
            pattern[4][4] = true;
            break;

        case LED_FACE_EXCLAMATION:
            pattern[0][1] = true;
            pattern[1][1] = true;
            pattern[2][1] = true;
            pattern[4][1] = true;
            pattern[0][3] = true;
            pattern[1][3] = true;
            pattern[2][3] = true;
            pattern[4][3] = true;
    }

    for(int row = 0; row < 5; row++) {
        for(int col = 0; col < 5; col++) {
            led_states[row][col] = pattern[row][col];
        }
    }
}