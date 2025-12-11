#include "octopawn_move_logic.h"

#include <string.h>
#include <stdio.h>

// Internal board representation.
static Piece logical_board[MATRIX_ROWS][MATRIX_COLS];

static bool white_to_move = true;

// Stores the last successfully applied move as a small string, i.e. "a1b2".
static char last_move_string[8];

// Track info about the last move for quality assessment
static bool last_move_was_capture = false;
static bool last_move_reached_back_rank = false; 

// Convert a (row_index, column_index) into a coordinate string.
// Top-left is a1, bottom-right is d4.
static void coordinate_to_notation(int row_index, int column_index, char output_coordinate[3]) {
    // Columns -> letters
    output_coordinate[0] = 'a' + column_index;

    // Rows -> numbers (top row = 1)
    int rank = row_index + 1;
    output_coordinate[1] = '0' + rank;

    output_coordinate[2] = '\0';
}

// Clear the internal logical board and set all squares to PIECE_EMPTY.
static void clear_logical_board(void) {
    for(int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        for(int column_index = 0; column_index < MATRIX_COLS; column_index++) {
            logical_board[row_index][column_index] = PIECE_EMPTY;
        }
    }
}

// Return true if the given row/column indices are inside the board.
static bool coordinates_in_bounds(int row_index, int column_index) {
    if(row_index < 0 || row_index >= MATRIX_ROWS) return false;
    if(column_index < 0 || column_index >= MATRIX_COLS) return false;
    return true;
}

// Return true if the piece is White, false otherwise.
static bool piece_is_white(Piece piece) {
    return piece == PIECE_WHITE_PAWN;
}

// Return true if the piece is Black, false otherwise.
static bool piece_is_black(Piece piece) {
    return piece == PIECE_BLACK_PAWN;
}

// Check if a move is legal for a specific side (used for win detection and normal play).
static bool move_is_legal_for_side(bool check_white, int from_row_index, int from_column_index, int to_row_index, int to_column_index) {
    if(!coordinates_in_bounds(from_row_index,from_column_index)) return false;
    if(!coordinates_in_bounds(to_row_index,to_column_index)) return false;

    Piece moving_piece = logical_board[from_row_index][from_column_index];
    Piece target_piece = logical_board[to_row_index][to_column_index];

    if(moving_piece == PIECE_EMPTY) return false;

    if(check_white && !piece_is_white(moving_piece)) return false;
    if(!check_white && !piece_is_black(moving_piece)) return false;

    int row_delta = to_row_index - from_row_index;
    int column_delta = to_column_index - from_column_index;

    int forward_direction = piece_is_white(moving_piece) ? -1 : 1;

    // Forward one square into empty
    if(column_delta == 0 && row_delta == forward_direction){
        if(target_piece == PIECE_EMPTY) return true;
        return false;
    }

    // Diagonal capture
    if(row_delta == forward_direction && (column_delta == -1 || column_delta == +1)){
        if(target_piece != PIECE_EMPTY &&
           ((piece_is_white(moving_piece) && piece_is_black(target_piece)) ||
            (piece_is_black(moving_piece) && piece_is_white(target_piece)))){
            return true;
        }
        return false;
    }

    return false;
}

static bool move_is_legal(int from_row_index, int from_column_index, int to_row_index, int to_column_index) {
    return move_is_legal_for_side(white_to_move, from_row_index, from_column_index, to_row_index, to_column_index);
}

// Return true if the given side has at least one legal move.
static bool side_has_any_legal_move(bool check_white) {
    for(int from_row_index = 0; from_row_index < MATRIX_ROWS; from_row_index++) {
        for(int from_column_index = 0; from_column_index < MATRIX_COLS; from_column_index++) {
            Piece piece = logical_board[from_row_index][from_column_index];

            if(check_white && !piece_is_white(piece)) continue;
            if(!check_white && !piece_is_black(piece)) continue;

            int forward_direction = check_white ? -1 : 1;

            // Forward
            int forward_row = from_row_index + forward_direction;
            if(coordinates_in_bounds(forward_row,from_column_index)) {
                if(move_is_legal_for_side(check_white,from_row_index,from_column_index,forward_row,from_column_index)) {
                    return true;
                }
            }

            // Diagonal left
            int diag_left_col = from_column_index - 1;
            if(coordinates_in_bounds(forward_row,diag_left_col)) {
                if(move_is_legal_for_side(check_white,from_row_index,from_column_index,forward_row,diag_left_col)) {
                    return true;
                }
            }

            // Diagonal right
            int diag_right_col = from_column_index + 1;
            if(coordinates_in_bounds(forward_row,diag_right_col)) {
                if(move_is_legal_for_side(check_white,from_row_index,from_column_index,forward_row,diag_right_col)) {
                    return true;
                }
            }
        }
    }
    return false;
}

// Initialize the internal Octopawn board and starting turn.
void move_logic_init(void) {
    clear_logical_board();

    // White pawns start on the bottom row (largest row index).
    // Black pawns start on the top row (row index 0).
    for(int column_index = 0; column_index < MATRIX_COLS; column_index++) {
        logical_board[MATRIX_ROWS - 1][column_index] = PIECE_WHITE_PAWN;
        logical_board[0][column_index] = PIECE_BLACK_PAWN;
    }

    white_to_move = true;
    last_move_string[0] = '\0';
    last_move_was_capture = false;
    last_move_reached_back_rank = false;
}

Piece move_logic_get_piece(int row_index, int column_index) {
    if(!coordinates_in_bounds(row_index,column_index)) return PIECE_EMPTY;
    return logical_board[row_index][column_index];
}

bool move_logic_is_white_turn(void){
    return white_to_move;
}

// Apply a move that we determined is legal
static void apply_move(int from_row_index,int from_column_index,int to_row_index,int to_column_index){
    Piece moving_piece = logical_board[from_row_index][from_column_index];
    Piece target_piece = logical_board[to_row_index][to_column_index];

    last_move_was_capture = (target_piece != PIECE_EMPTY);

    logical_board[to_row_index][to_column_index] = moving_piece;
    logical_board[from_row_index][from_column_index] = PIECE_EMPTY;

    // Track if this move reached the back rank                         
    last_move_reached_back_rank = false;
    if(piece_is_white(moving_piece) && to_row_index == 0) {
        last_move_reached_back_rank = true;
    }
    else if(piece_is_black(moving_piece) && to_row_index == MATRIX_ROWS-1) {
        last_move_reached_back_rank = true;
    }

    // Switch side to move.
    white_to_move = !white_to_move;
}

const char* move_logic_last_move_string(void) {
    return last_move_string;
}

bool move_logic_try_move(int from_row_index,int from_column_index,int to_row_index,int to_column_index) {
    if(!move_is_legal(from_row_index,from_column_index,to_row_index,to_column_index)) {
        return false;
    }

    char from_coordinate[3];
    char to_coordinate[3];
    coordinate_to_notation(from_row_index,from_column_index,from_coordinate);
    coordinate_to_notation(to_row_index,to_column_index,to_coordinate);

    snprintf(last_move_string,sizeof(last_move_string),"%s%s",from_coordinate,to_coordinate);

    apply_move(from_row_index,from_column_index,to_row_index,to_column_index);

    return true;
}

void move_logic_print_board(void) {
    printf("Logical board (W/B/.):\n");
    for(int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        printf("[ ");
        for(int column_index = 0; column_index < MATRIX_COLS; column_index++) {
            Piece piece = logical_board[row_index][column_index];
            char symbol = '.';
            if(piece == PIECE_WHITE_PAWN) symbol = 'W';
            else if(piece == PIECE_BLACK_PAWN) symbol = 'B';
            printf("%c ",symbol);
        }
        printf("]\n");
    }
    printf("\n");
}

// Returns true if the board matches the Octopawn starting layout
bool move_logic_verify_initial_position(uint8_t matrix[MATRIX_ROWS][MATRIX_COLS]) {
    static const uint8_t expected[4][4] = {
        {1,1,1,1},
        {0,0,0,0},
        {0,0,0,0},
        {1,1,1,1}
    };

    if(memcmp(matrix, expected, sizeof(expected)) == 0) {
        return true;
    }

    return false;
}

// Win checking for Octopawn:
// 1) Pawn reaches opposite back rank
// 2) One side has no pawns left
// 3) Side to move has no legal moves
int move_logic_check_win(void) {
    int white_pawns = 0;
    int black_pawns = 0;
    bool white_reached_back = false;
    bool black_reached_back = false;

    for(int row_index = 0; row_index < MATRIX_ROWS; row_index++) {
        for(int column_index = 0; column_index < MATRIX_COLS; column_index++) {
            Piece piece = logical_board[row_index][column_index];
            if(piece == PIECE_WHITE_PAWN) {
                white_pawns++;
                if(row_index == 0) {
                    white_reached_back = true;
                }
            }
            else if(piece == PIECE_BLACK_PAWN) {
                black_pawns++;
                if(row_index == MATRIX_ROWS - 1) {
                    black_reached_back = true;
                }
            }
        }
    }

    // Back rank wins
    if(white_reached_back) return 1;
    if(black_reached_back) return -1;

    // Captured all opponent pawns
    if(black_pawns == 0) return 1;
    if(white_pawns == 0) return -1;

    // Stalemate-style: side to move has no legal moves
    bool white_can_move = side_has_any_legal_move(true);
    bool black_can_move = side_has_any_legal_move(false);

    if(white_to_move && !white_can_move) return -1;
    if(!white_to_move && !black_can_move) return 1;

    return 0;
}

// Assess last move quality (simple heuristic)
move_quality_t move_logic_assess_last_move(void) {
    bool last_move_by_white = !white_to_move; // side that just moved

    int winner = move_logic_check_win();
    if(winner == 1 && last_move_by_white) return MOVE_QUALITY_GOOD;
    if(winner == -1 && !last_move_by_white) return MOVE_QUALITY_GOOD;

    // Zugzwang: opponent has no legal moves but game not yet won by back rank
    bool opponent_can_move = side_has_any_legal_move(!last_move_by_white);
    if(!opponent_can_move){
        return MOVE_QUALITY_ZUGZWANG;
    }

    // Count material
    int white_pawns = 0;
    int black_pawns = 0;
    for(int row_index = 0; row_index < MATRIX_ROWS; row_index++){
        for(int column_index = 0; column_index < MATRIX_COLS; column_index++){
            Piece piece = logical_board[row_index][column_index];
            if(piece == PIECE_WHITE_PAWN) white_pawns++;
            else if(piece == PIECE_BLACK_PAWN) black_pawns++;
        }
    }

    // Promotions or captures are generally "good"
    if(last_move_reached_back_rank || last_move_was_capture){
        return MOVE_QUALITY_GOOD;
    }

    // Quiet move while you are behind in pawns -> "bad"
    if(last_move_by_white && white_pawns < black_pawns){
        return MOVE_QUALITY_BAD;
    }
    if(!last_move_by_white && black_pawns < white_pawns){
        return MOVE_QUALITY_BAD;
    }

    // Otherwise "meh"
    return MOVE_QUALITY_MEH;
}

// Suggested move for side to move (greedy: prefer promotion, then capture, then any move)
bool move_logic_suggest_move(char out_text[5]) {
    if(out_text == NULL) return false;

    bool suggest_for_white = white_to_move;

    int best_score = -1000;
    int best_from_row = -1;
    int best_from_col = -1;
    int best_to_row = -1;
    int best_to_col = -1;

    for(int from_row_index = 0; from_row_index < MATRIX_ROWS; from_row_index++){
        for(int from_column_index = 0; from_column_index < MATRIX_COLS; from_column_index++){
            Piece piece = logical_board[from_row_index][from_column_index];

            if(suggest_for_white && !piece_is_white(piece)) continue;
            if(!suggest_for_white && !piece_is_black(piece)) continue;

            int forward_direction = suggest_for_white ? -1 : 1;

            int candidate_rows[3] = {
                from_row_index + forward_direction,  // forward
                from_row_index + forward_direction,  // diag left
                from_row_index + forward_direction   // diag right
            };
            int candidate_cols[3] = {
                from_column_index,                   // forward
                from_column_index - 1,               // diag left
                from_column_index + 1                // diag right
            };

            for(int index = 0; index < 3; index++){
                int to_row_index = candidate_rows[index];
                int to_column_index = candidate_cols[index];

                if(!coordinates_in_bounds(to_row_index,to_column_index)) continue;

                if(!move_is_legal_for_side(suggest_for_white,from_row_index,from_column_index,to_row_index,to_column_index)){
                    continue;
                }

                Piece target_piece = logical_board[to_row_index][to_column_index];

                int score = 0;

                // Promotion is most valuable
                if(suggest_for_white && to_row_index == 0) score += 20;
                if(!suggest_for_white && to_row_index == MATRIX_ROWS - 1) score += 20;

                // Captures are good
                if(target_piece != PIECE_EMPTY) score += 10;

                // Prefer central files slightly
                if(to_column_index == 1 || to_column_index == 2) score += 1;

                if(score > best_score){
                    best_score = score;
                    best_from_row = from_row_index;
                    best_from_col = from_column_index;
                    best_to_row = to_row_index;
                    best_to_col = to_column_index;
                }
            }
        }
    }

    if(best_score == -1000){
        return false;
    }

    char from_coordinate[3];
    char to_coordinate[3];
    coordinate_to_notation(best_from_row,best_from_col,from_coordinate);
    coordinate_to_notation(best_to_row,best_to_col,to_coordinate);

    out_text[0] = from_coordinate[0];
    out_text[1] = from_coordinate[1];
    out_text[2] = to_coordinate[0];
    out_text[3] = to_coordinate[1];
    out_text[4] = '\0';

    return true;
}