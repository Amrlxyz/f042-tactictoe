/*
 * tactictoe.h
 *
 *  Created on: Aug 29, 2025
 *      Author: amrlxyz
 */

#ifndef SRC_TACTICTOE_H_
#define SRC_TACTICTOE_H_

#include <stdint.h>


#define TTT_NUM_ROW     3
#define TTT_NUM_COL     3
#define TTT_NUM_CELL    (TTT_NUM_ROW * TTT_NUM_COL)

typedef enum {
    TTT_STATUS_OK = 0,
    TTT_STATUS_INVALID_MOVE = 1,
    TTT_STATUS_ERROR = -1,
} TTT_Status;


typedef enum {
    TTT_PLAYER_NONE = 0,
    TTT_PLAYER_X    = 'X',
    TTT_PLAYER_O    = 'O',
} TTT_Player;


typedef enum {
    TTT_SYM_X3      = 3,
    TTT_SYM_X2      = 2,
    TTT_SYM_X1      = 1,
    TTT_SYM_O3      = -3,
    TTT_SYM_O2      = -2,
    TTT_SYM_O1      = -1,
    TTT_SYM_EMPTY   = 0,
    TTT_SYM_WIN     = 0x0A,
} TTT_Symbol;


typedef union {
    int8_t flat[TTT_NUM_CELL];
    int8_t grid[TTT_NUM_ROW][TTT_NUM_COL];
} TTT_BoardState;


typedef struct {
    uint8_t pos12;
    uint8_t pos34;
    uint8_t pos56;
} TTT_PositionState;


TTT_BoardState* TTT_InitBoard(void);
TTT_BoardState* TTT_GetBoard(void);

uint32_t TTT_PlayMove(TTT_Player player, uint32_t flatIndex);
TTT_Player TTT_CheckWinner(void);
uint8_t TTT_GetBestMove(const TTT_BoardState* board_state, TTT_Player player);

#endif /* SRC_TACTICTOE_H_ */
