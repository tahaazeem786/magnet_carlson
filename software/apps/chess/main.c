#include <stdio.h>
#include <stdbool.h>

#include "app_timer.h"
#include "sx1509.h"
#include "buttons.h"
#include "reed_matrix.h"
#include "octopawn_move_logic.h"
#include "led_matrix.h"
#include "nrf_twi_mngr.h"
#include "speaker.h"

NRF_TWI_MNGR_DEF(twi_mngr_instance, 4, 0);

static uint8_t previous_board[MATRIX_ROWS][MATRIX_COLS];
static uint8_t current_board[MATRIX_ROWS][MATRIX_COLS];

// Detect the "from" and "to" squares based on reed matrix deltas.
// normal moves: 1 disappearance, 1 appearance
// captures: 1 disappearance, 0 appearances
static bool detect_move(int *from_row,int *from_col,int *to_row,int *to_col) {
    int disappear_count = 0;
    int appear_count = 0;

    int disappear_rows[2];
    int disappear_cols[2];
    int appear_rows[1];
    int appear_cols[1];

    for(int row = 0; row < MATRIX_ROWS; row++) {
        for(int col = 0; col < MATRIX_COLS; col++) {
            int old_value = previous_board[row][col];
            int new_value = current_board[row][col];

            if(old_value == 1 && new_value == 0) {
                if(disappear_count < 2) {
                    disappear_rows[disappear_count] = row;
                    disappear_cols[disappear_count] = col;
                }
                disappear_count++;
            }
            else if(old_value == 0 && new_value == 1) {
                if(appear_count < 1) {
                    appear_rows[appear_count] = row;
                    appear_cols[appear_count] = col;
                }
                appear_count++;
            }
        }
    }

    // Simple move: one piece moved from A to B
    if(disappear_count == 1 && appear_count == 1) {
        *from_row = disappear_rows[0];
        *from_col = disappear_cols[0];
        *to_row   = appear_rows[0];
        *to_col   = appear_cols[0];
        return true;
    }

    // Capture: piece moved off its square onto one of the diagonal enemy pawns.
    // Physically this looks like: 1 disappearance, 0 appearances.
    if(disappear_count == 1 && appear_count == 0) {
        int start_row = disappear_rows[0];
        int start_col = disappear_cols[0];

        bool white_turn = move_logic_is_white_turn();
        int forward_step = white_turn ? -1 : 1;

        int candidate_rows[2] = { start_row + forward_step, start_row + forward_step };
        int candidate_cols[2] = { start_col - 1, start_col + 1 };

        for(int i = 0; i < 2; i++) {
            int end_row = candidate_rows[i];
            int end_col = candidate_cols[i];

            if(end_row < 0 || end_row >= MATRIX_ROWS) continue;
            if(end_col < 0 || end_col >= MATRIX_COLS) continue;

            Piece target_piece = move_logic_get_piece(end_row,end_col);

            bool enemy_piece = (white_turn && target_piece == PIECE_BLACK_PAWN) || (!white_turn && target_piece == PIECE_WHITE_PAWN);

            if(enemy_piece) {
                *from_row = start_row;
                *from_col = start_col;
                *to_row   = end_row;
                *to_col   = end_col;
                return true;
            }
        }

        // No valid capture target found
        return false;
    }

    // Anything else (multiple disappears/appears) is ambiguous
    return false;
}


int main(void) {
    printf("Octopawn starting...\n");

    // Initialize I2C
    nrf_drv_twi_config_t i2c_config = {
        .scl = SX1509_SCL_PIN,
        .sda = SX1509_SDA_PIN,
        .frequency = NRF_DRV_TWI_FREQ_100K,
        .interrupt_priority = APP_IRQ_PRIORITY_HIGH,
        .clear_bus_init = false
    };

    if(nrf_twi_mngr_init(&twi_mngr_instance, &i2c_config) != NRF_SUCCESS) {
        printf("I2C init failed\n");
        return -1;
    }

    // Init everything
    sx1509_init(&twi_mngr_instance);
    led_matrix_init();
    speaker_init();
    speaker_play_startup();

    // Startup marquee
    led_matrix_scroll_text("OCTOPAWN");

    reed_matrix_init();
    buttons_init();
    move_logic_init();

    // Read initial board state
    reed_matrix_scan(previous_board);
    reed_matrix_print(previous_board);

    // Show logical board with W/B/.
    move_logic_print_board();

    if(!move_logic_verify_initial_position(previous_board)) {
        printf("ERROR: Board is not in starting position!\n");
        led_matrix_scroll_text("ERROR");
        return -1;
    }

    // Leave LED matrix blank after startup
    led_matrix_clear();

    while(true) {

        // Confirm move
        if(buttons_get_and_clear(BUTTON_A)){

            printf("\nButton A pressed — attempting move...\n");

            reed_matrix_scan(current_board);

            int from_row = -1;
            int from_col = -1;
            int to_row = -1;
            int to_col = -1;

            bool move_detected = detect_move(&from_row,&from_col,&to_row,&to_col);

            if(!move_detected) {
                led_matrix_show_face(LED_FACE_CROSS);
                speaker_play_bad_move();
                printf("Move unreadable\n");
                printf("Debugging Board\n");
                reed_matrix_print(current_board);
                continue;
            }

            bool success = move_logic_try_move(from_row,from_col,to_row,to_col);

            if(!success) {
                led_matrix_show_face(LED_FACE_EXCLAMATION);
                speaker_play_bad_move();
                printf("Invalid move: violates Octopawn rules.\n");
                printf("Debugging Board\n");
                reed_matrix_print(current_board);
                continue;
            }

            printf("Move OK: %s\n", move_logic_last_move_string());

            // Show logical board with W/B/. only
            move_logic_print_board();

            // Commit new physical baseline
            reed_matrix_copy(previous_board,current_board);

            // Assess move quality -> pick face
            move_quality_t quality = move_logic_assess_last_move();
            switch(quality) {
                case MOVE_QUALITY_GOOD:
                    led_matrix_show_face(LED_FACE_GOOD);
                    speaker_play_good_move();
                    break;

                case MOVE_QUALITY_MEH:
                    led_matrix_show_face(LED_FACE_MEH);
                    speaker_play_meh_move();
                    break;

                case MOVE_QUALITY_BAD:
                    led_matrix_show_face(LED_FACE_BAD);
                    speaker_play_bad_move();
                    break;

                case MOVE_QUALITY_ZUGZWANG:
                    led_matrix_show_face(LED_FACE_ZUGZWANG);
                    speaker_play_zugzwang();
                    break;
            }


            int winner = move_logic_check_win();
            if(winner == 1) {
                printf("White wins!\n");
                speaker_play_game_over_white();
                led_matrix_scroll_text("WHITE WINS");
                led_matrix_clear();
            }
            else if(winner == -1) {
                printf("Black wins!\n");
                speaker_play_game_over_black();
                led_matrix_scroll_text("BLACK WINS");
                led_matrix_clear();
            }
        }

        // Suggested move
        if(buttons_get_and_clear(BUTTON_B)) {
            speaker_play_suggestion_cue();
            char suggestion[5];
            if(move_logic_suggest_move(suggestion)) {
                printf("Suggested move: %s\n", suggestion);
                led_matrix_scroll_text(suggestion);
            }
            else {
                printf("No legal moves.\n");
                led_matrix_scroll_text("NONE");
            }
            led_matrix_clear();
        }

        __WFE(); // Sleep mi mi mi mi mi
    }
}