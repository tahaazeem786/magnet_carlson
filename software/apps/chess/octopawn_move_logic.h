#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "reed_matrix.h"  // for MATRIX_ROWS and MATRIX_COLS

// Internal piece types
typedef enum {
    PIECE_EMPTY,
    PIECE_WHITE_PAWN,
    PIECE_BLACK_PAWN
} Piece;

// Move quality classification
typedef enum {
    MOVE_QUALITY_GOOD,
    MOVE_QUALITY_MEH,
    MOVE_QUALITY_BAD,
    MOVE_QUALITY_ZUGZWANG
} move_quality_t;

// Initialize the internal Octopawn board and set the starting position
// Top row is all black pawns and bottom row is all white pawns
void move_logic_init(void);

// Return the piece at the given board location.
Piece move_logic_get_piece(int row_index,int column_index);

// Return true if it is White's turn to move, false if it is Black's turn.
bool move_logic_is_white_turn(void);

// Try to apply a move from (from_row, from_col) to (to_row, to_col).
// Returns true if the move is legal under Octopawn rules and updates the board.
// Returns false and leaves the board unchanged if the move is illegal.
bool move_logic_try_move(int from_row_index,int from_column_index,int to_row_index,int to_column_index);

// Return a string describing the last successfully applied move
// Simple notation: i.e. "a1b2"
const char* move_logic_last_move_string(void);

// Prints a visual representation of the logical board
// B = black pawn, W = white pawn, . = empty
void move_logic_print_board(void);

// Returns true if the *physical* board matches the Octopawn starting layout
bool move_logic_verify_initial_position(uint8_t matrix[MATRIX_ROWS][MATRIX_COLS]);

// Returns:
//  1  if White wins
// -1  if Black wins
//  0  if no winner yet
int move_logic_check_win(void);

// Assess the quality of the *last* move just played
move_quality_t move_logic_assess_last_move(void);

// Compute a suggested move for the side to move.
// On success, out_text is "a1b2" and function returns true.
bool move_logic_suggest_move(char out_text[5]);