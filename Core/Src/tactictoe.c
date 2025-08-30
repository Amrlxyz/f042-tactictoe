/*
 * tactictoe.c
 *
 *  Created on: Aug 29, 2025
 *      Author: amrlxyz
 */

#include "tactictoe.h"
#include <string.h>

TTT_BoardState game_board;



// Init or Reset board
TTT_BoardState* TTT_InitBoard(void){
    memset(&game_board, 0, sizeof(TTT_BoardState));
    return &game_board;
}


TTT_BoardState* TTT_GetBoard(void){
    return &game_board;
}


// Return -1 if invalid move, 0 if OK
uint32_t TTT_PlayMove(TTT_Player player, uint32_t flatIndex){

    // Check if move is valid
    if (game_board.flat[flatIndex] != TTT_SYM_EMPTY)
        return TTT_STATUS_INVALID_MOVE;

    // Reduce all other symbols life
    for (int row = 0; row < TTT_NUM_ROW; row++){
        for (int col = 0; col < TTT_NUM_ROW; col++){
            if (game_board.grid[row][col] > 0 && player == TTT_PLAYER_X)
                game_board.grid[row][col] -= 1;
            else if (game_board.grid[row][col] < 0 && player == TTT_PLAYER_O)
                game_board.grid[row][col] += 1;
        }
    }

    // Add the new symbol
    if (player == TTT_PLAYER_X){
        game_board.flat[flatIndex] = TTT_SYM_X3;
    } else {
        game_board.flat[flatIndex] = TTT_SYM_O3;
    }

    return TTT_STATUS_OK;
}


// Returns the player if there is a winner, 0 otherwise
TTT_Player TTT_CheckWinner(void){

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

        for (int col = 0; col < TTT_NUM_ROW; col++){

            // Check for horizontal wins
            if (game_board.grid[row][col] == 0){
                x_not_win_hzt = 1;
                o_not_win_hzt = 1;
            } else if (game_board.grid[row][col] < 0){
                x_not_win_hzt = 1;
            } else if (game_board.grid[row][col] > 0){
                o_not_win_hzt = 1;
            }

            // Check for horizontal wins (inverted row and col)
            if (game_board.grid[col][row] == 0){
                x_not_win_vrt = 1;
                o_not_win_vrt = 1;
            } else if (game_board.grid[col][row] <= 0){
                x_not_win_vrt = 1;
            } else if (game_board.grid[col][row] > 0){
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
    if (game_board.grid[0][0] < 0 &&
        game_board.grid[1][1] < 0 &&
        game_board.grid[2][2] < 0)
        return TTT_PLAYER_O;
    else if (game_board.grid[0][0] > 0 &&
             game_board.grid[1][1] > 0 &&
             game_board.grid[2][2] > 0)
        return TTT_PLAYER_X;

    // Check anti-diagonal (top-right to bottom-left)
    if (game_board.grid[0][2] < 0 &&
        game_board.grid[1][1] < 0 &&
        game_board.grid[2][0] < 0)
        return TTT_PLAYER_O;
    else if (game_board.grid[0][2] > 0 &&
             game_board.grid[1][1] > 0 &&
             game_board.grid[2][0] > 0)
        return TTT_PLAYER_X;

    // No one won (Return 0)
    return TTT_PLAYER_NONE;
}


