/*
 * tactictoe.c
 *
 *  Created on: Aug 29, 2025
 *      Author: amrlxyz
 */

#include "tactictoe.h"
#include <string.h>
#include <stdlib.h>


#include "tactictoe_states.h"
#include "main.h"

#define ENABLE_RANDOM 1

#define POS_ENCODING_SIZE 3
#define POS_ENCODING_ARR_LEN 6

#define TRNS_MAP_LEN 8

#define MINIMAX_DEPTH 14
#define MINIMAX_TERMINAL_SCORE 20

typedef struct {
    uint8_t state[POS_ENCODING_SIZE];
    uint8_t moves;
    int8_t score_x;
    int8_t score_o;
} TTT_StateEntry;

const uint8_t TRANSFORMATION_MAPS[TRNS_MAP_LEN][TTT_NUM_CELL] = {
    {0, 1, 2, 3, 4, 5, 6, 7, 8}, // 0: Identity
    {2, 5, 8, 1, 4, 7, 0, 3, 6}, // 1: Rotate 90  degrees CC
    {8, 7, 6, 5, 4, 3, 2, 1, 0}, // 2: Rotate 180 degrees CC
    {6, 3, 0, 7, 4, 1, 8, 5, 2}, // 3: Rotate 270 degrees CC
    {2, 1, 0, 5, 4, 3, 8, 7, 6}, // 4: Flip horizontally
    {0, 3, 6, 1, 4, 7, 2, 5, 8}, // 5: Flip Horizontally -> Rotate 90  CC (TL / BR Sym)
    {6, 7, 8, 3, 4, 5, 0, 1, 2}, // 6: Flip Horizontally -> Rotate 180 CC (Vertical Flip)
    {8, 5, 2, 7, 4, 1, 6, 3, 0}, // 7: Flip Horizontally -> Rotate 270 CC (TR / BL Sym)
};


TTT_BoardState game_board;



uint8_t             debug_prevStateCanonical[POS_ENCODING_SIZE];
uint8_t             debug_transformIndex;
volatile int32_t    debug_score;
volatile uint8_t    debug_bestMove;





// Init or Reset board
TTT_BoardState* TTT_InitBoard(void){
    memset(&game_board, 0, sizeof(TTT_BoardState));
    return &game_board;
}


TTT_BoardState* TTT_GetBoard(void){
    return &game_board;
}


// Return -1 if invalid move, 0 if OK and move is played
// Does not switch the current player to the next
uint32_t TTT_PlayMove(TTT_BoardState* board, TTT_Player player, uint32_t flatIndex){

    // Check if move is valid
    if (flatIndex > 9)
        return TTT_STATUS_INVALID_MOVE;

    if (board->flat[flatIndex] != TTT_SYM_EMPTY)
        return TTT_STATUS_INVALID_MOVE;

    // Reduce all other symbols life
    for (int row = 0; row < TTT_NUM_ROW; row++){
        for (int col = 0; col < TTT_NUM_ROW; col++){
            if (board->grid[row][col] > 0 && player == TTT_PLAYER_X)
                board->grid[row][col] -= 1;
            else if (board->grid[row][col] < 0 && player == TTT_PLAYER_O)
                board->grid[row][col] += 1;
        }
    }

    // Add the new symbol
    if (player == TTT_PLAYER_X){
        board->flat[flatIndex] = TTT_SYM_X3;
    } else {
        board->flat[flatIndex] = TTT_SYM_O3;
    }

    return TTT_STATUS_OK;
}


// Returns the player if there is a winner, 0 otherwise
TTT_Player TTT_CheckWinner(const TTT_BoardState *board){

    // win flags
    uint8_t x_not_win_hzt;
    uint8_t o_not_win_hzt;
    uint8_t x_not_win_vrt;
    uint8_t o_not_win_vrt;

    // Check for straight win conditions
    for (int row = 0; row < TTT_NUM_ROW; row++){
        x_not_win_hzt = 0;
        o_not_win_hzt = 0;
        x_not_win_vrt = 0;
        o_not_win_vrt = 0;

        for (int col = 0; col < TTT_NUM_COL; col++){

            // Check for horizontal wins
            if (board->grid[row][col] == 0){
                x_not_win_hzt = 1;
                o_not_win_hzt = 1;
            } else if (board->grid[row][col] < 0){
                x_not_win_hzt = 1;
            } else if (board->grid[row][col] > 0){
                o_not_win_hzt = 1;
            }

            // Check for horizontal wins (inverted row and col)
            if (board->grid[col][row] == 0){
                x_not_win_vrt = 1;
                o_not_win_vrt = 1;
            } else if (board->grid[col][row] < 0){
                x_not_win_vrt = 1;
            } else if (board->grid[col][row] > 0){
                o_not_win_vrt = 1;
            }
        }

        // Return the results
        if (x_not_win_hzt == 0 || x_not_win_vrt == 0){
            return TTT_PLAYER_X;
        } else if (o_not_win_hzt == 0 || o_not_win_vrt == 0){
            return TTT_PLAYER_O;
        }
    }

    // Check main diagonal (top-left to bottom-right)
    if (board->grid[0][0] < 0 &&
        board->grid[1][1] < 0 &&
        board->grid[2][2] < 0)
        return TTT_PLAYER_O;
    else if (board->grid[0][0] > 0 &&
             board->grid[1][1] > 0 &&
             board->grid[2][2] > 0)
        return TTT_PLAYER_X;

    // Check anti-diagonal (top-right to bottom-left)
    if (board->grid[0][2] < 0 &&
        board->grid[1][1] < 0 &&
        board->grid[2][0] < 0)
        return TTT_PLAYER_O;
    else if (board->grid[0][2] > 0 &&
             board->grid[1][1] > 0 &&
             board->grid[2][0] > 0)
        return TTT_PLAYER_X;

    // No one won (Return 0)
    return TTT_PLAYER_NONE;
}


static void encodeState(const TTT_BoardState* board_state, uint8_t* encodedBytes){

    uint8_t positionArr[POS_ENCODING_ARR_LEN];
    memset(positionArr, 0x0F, POS_ENCODING_ARR_LEN);

    for (int c = 0; c < TTT_NUM_CELL; c++){
        TTT_Symbol sym = board_state->flat[c];
        switch (sym){
        case TTT_SYM_O3:
            positionArr[0] = c;
            break;
        case TTT_SYM_O2:
            positionArr[1] = c;
            break;
        case TTT_SYM_O1:
            positionArr[2] = c;
            break;
        case TTT_SYM_X1:
            positionArr[3] = c;
            break;
        case TTT_SYM_X2:
            positionArr[4] = c;
            break;
        case TTT_SYM_X3:
            positionArr[5] = c;
            break;
        default:
            break;
        }
    }

    encodedBytes[0] = (positionArr[0] & 0x0F) << 4 | positionArr[1];
    encodedBytes[1] = (positionArr[2] & 0x0F) << 4 | positionArr[3];
    encodedBytes[2] = (positionArr[4] & 0x0F) << 4 | positionArr[5];
}


static void getCanonicalState(const TTT_BoardState* board_state, uint8_t* canonicalState, uint8_t* transformIndex){

    *transformIndex = 0;
    encodeState(board_state, canonicalState);
    uint8_t newEncodedState[POS_ENCODING_SIZE];
    TTT_BoardState newState;

    for (int t = 0; t < TRNS_MAP_LEN; t++){
        for (int c = 0; c < TTT_NUM_CELL; c++){
            newState.flat[c] = board_state->flat[TRANSFORMATION_MAPS[t][c]];
        }

        encodeState(&newState, newEncodedState);

        // --- COMPARE ---
        // memcmp is the C way to compare byte arrays. It returns:
        // < 0 if the first buffer is smaller than the second.
        // > 0 if the first buffer is larger.
        // = 0 if they are equal.
        if (memcmp(newEncodedState, canonicalState, POS_ENCODING_SIZE) < 0){
            memcpy(canonicalState, newEncodedState, sizeof(newEncodedState));
            *transformIndex = t;
        }
    }
}

// Comparison function needed for bsearch
static int compareEncodedStates(const void* a, const void* b) {
    const TTT_StateEntry* state_a = (const TTT_StateEntry*)a;
    const TTT_StateEntry* state_b = (const TTT_StateEntry*)b;
    return memcmp(state_a->state, state_b->state, POS_ENCODING_SIZE);
}


static TTT_StateEntry *searchEntry(const TTT_BoardState* board_state, uint8_t *transformIndex){

    TTT_StateEntry searchkey;

    getCanonicalState(board_state, searchkey.state, transformIndex);

    TTT_StateEntry* foundEntry = bsearch(
        &searchkey,                 // Key to search for
        precalculatedMoves,         // Array to search in
        precalculatedMoves_size,    // Number of elements in the array
        sizeof(TTT_StateEntry),     // Size of each element
        compareEncodedStates        // The comparison function
    );

    return foundEntry;
}


// From Wikipedia:
//function alphabeta(node, depth, α, β, maximizingPlayer) is
//    if depth == 0 or node is terminal then
//        return the heuristic value of node
//    if maximizingPlayer then
//        value := −∞
//        for each child of node do
//            value := max(value, alphabeta(child, depth − 1, α, β, FALSE))
//            if value ≥ β then
//                break (* β cutoff *)
//            α := max(α, value)
//        return value
//    else
//        value := +∞
//        for each child of node do
//            value := min(value, alphabeta(child, depth − 1, α, β, TRUE))
//            if value ≤ α then
//                break (* α cutoff *)
//            β := min(β, value)
//        return value
//
//(* Initial call *)
//alphabeta(origin, depth, −∞, +∞, TRUE)


static int32_t heuristicFx(const TTT_BoardState* board, TTT_Player player, int8_t depth){

    TTT_Player winner = TTT_CheckWinner(board);

    if (winner == TTT_PLAYER_X){
        return  MINIMAX_TERMINAL_SCORE + depth;
    } else if (winner == TTT_PLAYER_O){
        return -MINIMAX_TERMINAL_SCORE - depth;
    }

//    int dia1_sum = board->grid[0][0] + board->grid[1][1] + board->grid[2][2];
//    int dia2_sum = board->grid[0][2] + board->grid[1][1] + board->grid[2][0];
//
//    if ((dia1_sum == 5 || dia2_sum == 5) && player == TTT_PLAYER_X)
//        return  (MINIMAX_TERMINAL_SCORE + depth - 1);
//    else if ((dia1_sum == -5 || dia2_sum == -5) && player == TTT_PLAYER_O)
//        return -(MINIMAX_TERMINAL_SCORE + depth - 1);
//
//    for (int row = 0; row < TTT_NUM_ROW; row++){
//
//        int hor_sum = 0;
//        int ver_sum = 0;
//
//        for (int col = 0; col < TTT_NUM_COL; col++){
//
//            hor_sum += board->grid[row][col];
//            ver_sum += board->grid[col][row];
//        }
//
//        if ((hor_sum == 5 || ver_sum == 5) && player == TTT_PLAYER_X)
//            return  (MINIMAX_TERMINAL_SCORE + depth - 1);
//        else if ((hor_sum == -5 || ver_sum == -5) && player == TTT_PLAYER_O)
//            return -(MINIMAX_TERMINAL_SCORE + depth - 1);
//    }

    return 0;
}


static int32_t minimax(const TTT_BoardState *board, int8_t depth, int8_t alpha, int8_t beta, TTT_Player player){

    int32_t value;
    TTT_BoardState newBoard;
    TTT_Player nextPlayer = (player == TTT_PLAYER_X ? TTT_PLAYER_O : TTT_PLAYER_X);

    value = heuristicFx(board, player, depth);
    if (value)
        return value;

    uint8_t transformIndex;
    TTT_StateEntry *foundEntry = searchEntry(board, &transformIndex);

    if (foundEntry != NULL){
        if (player == TTT_PLAYER_X){
            if (foundEntry->score_x != 0x7F)
                return foundEntry->score_x + depth;
            else
                Error_Handler();
        }
        else {
            if (foundEntry->score_o != 0x7F)
                return foundEntry->score_o - depth;
            else
                Error_Handler();
        }
    }

    if (depth == 0)
        return 0;
//    if (depth == 0 || TTT_CheckWinner(board))
//        return depth * (TTT_CheckWinner(board) == TTT_PLAYER_X ? 1 : -1);


    if (player == TTT_PLAYER_X){
        value = INT32_MIN;
        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (board->flat[c] == TTT_SYM_EMPTY){
                // Copy the original board
                newBoard = *board;
                TTT_PlayMove(&newBoard, player, c);
                int32_t newValue = minimax(&newBoard, depth-1, alpha, beta, nextPlayer);
                if (newValue >= value){
                    value = newValue;
                }
                if (value >= beta)
                    break;              // (* β  cutoff *)
                if (value > alpha)
                    alpha = value;
            }
        }
        return value;

    } else {
        value = INT32_MAX;
        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (board->flat[c] == TTT_SYM_EMPTY){
                // Copy the original board
                newBoard = *board;
                TTT_PlayMove(&newBoard, player, c);
                int32_t newValue = minimax(&newBoard, depth-1, alpha, beta, nextPlayer);
                if (newValue <= value){
                    value = newValue;
                }
                if (value <= alpha)
                    break;              // (* α cutoff *)
                if (value < beta)
                    beta = value;
            }
        }
        return value;
    }
}


static void findBestMove(const TTT_BoardState *board, int8_t depth, int8_t alpha, int8_t beta, TTT_Player player, uint8_t* bestMove){

    int32_t value;
    TTT_BoardState newBoard;
    TTT_Player nextPlayer = (player == TTT_PLAYER_X ? TTT_PLAYER_O : TTT_PLAYER_X);
    *bestMove = -1;

    if (depth == 0 || TTT_CheckWinner(board)){
        Error_Handler();
        return;
    }


    if (player == TTT_PLAYER_X){
        value = INT32_MIN;
        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (board->flat[c] == TTT_SYM_EMPTY){
                // Copy the original board
                newBoard = *board;
                TTT_PlayMove(&newBoard, player, c);
                int32_t newValue = minimax(&newBoard, depth-1, alpha, beta, nextPlayer);
                if (newValue >= value){
                    value = newValue;
                    *bestMove = c;
                }
//                if (value >= beta)
//                    break;              // (* β  cutoff *)
//                if (value > alpha)
//                    alpha = value;
            }
        }
    } else {
        value = INT32_MAX;
        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (board->flat[c] == TTT_SYM_EMPTY){
                // Copy the original board
                newBoard = *board;
                TTT_PlayMove(&newBoard, player, c);
                int32_t newValue = minimax(&newBoard, depth-1, alpha, beta, nextPlayer);
                if (newValue <= value){
                    value = newValue;
                    *bestMove = c;
                }
//                if (value <= alpha)
//                    break;              // (* α cutoff *)
//                if (value < beta)
//                    beta = value;
            }
        }
    }

    debug_score = value;
    debug_bestMove = *bestMove;
    return;
}



uint8_t TTT_GetBestMove(const TTT_BoardState* board_state, TTT_Player player, uint32_t randSeed){

    uint8_t bestMove = -1;  // Default return as -1 not found
    uint8_t transformIndex;
    TTT_StateEntry *foundEntry = searchEntry(board_state, &transformIndex);

    if (foundEntry == NULL){
        findBestMove(board_state, MINIMAX_DEPTH, INT8_MIN, INT8_MAX, player, &bestMove);
    } else {
        bestMove = (foundEntry->moves >> (player == TTT_PLAYER_X ? 4 : 0)) & 0x0F;
        if (bestMove != 0x0F)
            bestMove = TRANSFORMATION_MAPS[transformIndex][bestMove];
        else {
//            // Entry found but no best move
//            // Shouldnt be possible but the way the precalculated moves is made,
//            // there was an oversight during optimisation of steps to winning
//            findBestMove(board_state, MINIMAX_DEPTH, INT8_MIN, INT8_MAX, player, &bestMove);
            Error_Handler();
        }
    }


    if (ENABLE_RANDOM) {

        uint8_t symMoveList[9] = {0};
        uint8_t symMoveIndex = 0;

        TTT_BoardState bestMoveState = *board_state;
        uint8_t        bestMoveStateCanonical[POS_ENCODING_SIZE] = {0};
        uint8_t        txIndex;

        TTT_PlayMove(&bestMoveState, player, bestMove);
        getCanonicalState(&bestMoveState, bestMoveStateCanonical, &txIndex);


        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (board_state->flat[c] == TTT_SYM_EMPTY){

                TTT_BoardState otherState = *board_state;
                uint8_t        otherStateCanonical[POS_ENCODING_SIZE] = {0};

                // If the resulting canonical tate is the same as the best move state, store the move
                TTT_PlayMove(&otherState, player, c);
                getCanonicalState(&otherState, otherStateCanonical, &txIndex);

                if (memcmp(bestMoveStateCanonical, otherStateCanonical, POS_ENCODING_SIZE) == 0)
                    symMoveList[symMoveIndex++] = c;
            }
        }

        bestMove = symMoveList[randSeed % symMoveIndex];
    }


    getCanonicalState(board_state, debug_prevStateCanonical, &debug_transformIndex);

    return bestMove;
}










