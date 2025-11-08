/*
 * SK6805.h
 *
 *  Created on: Aug 29, 2025
 *      Author: amrlxyz
 */

#ifndef INC_SK6805_H_
#define INC_SK6805_H_

#include "stm32f0xx_hal.h"
#include "tactictoe.h"


#define SK6805_NUM_LED          15
#define SK6805_NUM_LED_CELL     5
#define SK6805_NUM_ROW          3
#define SK6805_NUM_COL          3
#define SK6805_NUM_CELL         (SK6805_NUM_ROW * SK6805_NUM_COL)

typedef union {

    struct {
      uint8_t b;
      uint8_t r;
      uint8_t g;
    } colour;

    uint32_t data;

} SK6805_LED_DATA;


typedef enum {
    SK6805_COLOUR_OFF,
    SK6805_COLOUR_RED,
    SK6805_COLOUR_GREEN,
    SK6805_COLOUR_BLUE,
    SK6805_COLOUR_WHITE,
} SK6805_Colours;


void SK6805_Init(void);
void SK6805_SetColour(uint8_t row, uint8_t index, uint8_t r, uint8_t g, uint8_t b);
void SK6805_SetCell(TTT_Symbol sym, uint8_t row, uint8_t col, uint8_t anim_counter, TTT_Player turn, uint8_t shadeEnabled);
HAL_StatusTypeDef SK6805_Update(void);

void SK6805_Callback(TIM_HandleTypeDef *htim);










#endif /* INC_SK6805_H_ */
