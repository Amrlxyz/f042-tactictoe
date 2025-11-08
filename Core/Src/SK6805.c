/*
 * SK6805.c
 *
 *  Created on: Aug 29, 2025
 *      Author: amrlxyz
 */

#include "SK6805.h"

#include "stm32f0xx_hal.h"
#include "tim.h"

// WS2812B
#define SK6805_HI               44 // 0.6 us (0.6us / 1.25us * 60 = 29)
#define SK6805_LO               14 // 0.3 us (0.3us / 1.25us * 60 = 14)

// SK6805
//#define SK6805_HI               29 // 0.6 us (0.6us / 1.25us * 60 = 29)
//#define SK6805_LO               14 // 0.3 us (0.3us / 1.25us * 60 = 14)

#define SK6805_RST_PERIOD       64 // 80 us
#define SK6805_BITS_PER_LED     24 // Bit order: G7...G0 R7...R0 B7...B0
#define SK6805_DMA_BUF_LEN      ((SK6805_BITS_PER_LED * SK6805_NUM_LED) + SK6805_RST_PERIOD * 2) // in bits

const uint8_t SK6805_SYM_X      = 0b11011111;
const uint8_t SK6805_SYM_O      = 0b11011111;
const uint8_t SK6805_SYM_EMPTY  = 0b00000000;
const uint8_t SK6805_SYM_DOT    = 0b01010101;

SK6805_LED_DATA     SK6805_ARR[SK6805_NUM_ROW][SK6805_NUM_LED] = {0};
uint8_t             SK6805_DMA_BUF[SK6805_NUM_ROW][SK6805_DMA_BUF_LEN] = {0};
volatile uint8_t    SK6805_DMA_COMPLETE_FLAG[SK6805_NUM_ROW] = {0};


const uint8_t SK6805_Brightness = 2;
const uint8_t BRIGHTNESS_SCALE_STEP = 4;


void SK6805_Init(void){
    for (int i = 0; i < SK6805_DMA_BUF_LEN; i++){
        for (int row = 0; row < SK6805_NUM_ROW; row++){
            SK6805_DMA_BUF[row][i] = 0;
        }
    }
    SK6805_DMA_COMPLETE_FLAG[0] = 1;
    SK6805_DMA_COMPLETE_FLAG[1] = 1;
    SK6805_DMA_COMPLETE_FLAG[2] = 1;
}

void SK6805_SetColour(uint8_t row, uint8_t index, uint8_t r, uint8_t g, uint8_t b){
    SK6805_ARR[row][index].colour.r = r;
    SK6805_ARR[row][index].colour.g = g;
    SK6805_ARR[row][index].colour.b = b;
}


void SK6805_SetCell(TTT_Symbol sym, uint8_t row, uint8_t col, uint8_t anim_counter, TTT_Player turn, uint8_t shadeEnabled)
{
    uint8_t symbol_ptr;
    SK6805_Colours colour;
    uint8_t base_brightness = SK6805_Brightness;

    switch (sym)
    {
    // X Symbol
    case TTT_SYM_X3:
        base_brightness *= BRIGHTNESS_SCALE_STEP;
    case TTT_SYM_X2:
        base_brightness *= BRIGHTNESS_SCALE_STEP;
        symbol_ptr = SK6805_SYM_X;
        colour = SK6805_COLOUR_RED;
        break;
    case TTT_SYM_X1:
        if (turn == TTT_PLAYER_X)
            symbol_ptr = SK6805_SYM_X >> anim_counter;
        else
            symbol_ptr = SK6805_SYM_X;
        colour = SK6805_COLOUR_RED;
        break;

    // O Symbol
    case TTT_SYM_O3:
        base_brightness *= BRIGHTNESS_SCALE_STEP;
    case TTT_SYM_O2:
        base_brightness *= BRIGHTNESS_SCALE_STEP;
        symbol_ptr = SK6805_SYM_O;
        colour = SK6805_COLOUR_GREEN;
        break;
    case TTT_SYM_O1:
        if (turn == TTT_PLAYER_O)
            symbol_ptr = SK6805_SYM_O >> anim_counter;
        else
            symbol_ptr = SK6805_SYM_O;
        colour = SK6805_COLOUR_GREEN;
        break;

    // Others
    case TTT_SYM_EMPTY:
        symbol_ptr = SK6805_SYM_EMPTY;
        colour = SK6805_COLOUR_OFF;
        break;
    case TTT_SYM_WIN:
        base_brightness *= BRIGHTNESS_SCALE_STEP;
        symbol_ptr = SK6805_SYM_DOT >> anim_counter;
        colour = SK6805_COLOUR_WHITE;
        break;
    default:
        return;
    }


    for (int i = 0; i < SK6805_NUM_LED_CELL; i++)
    {

        if (!shadeEnabled)
            base_brightness = SK6805_Brightness * BRIGHTNESS_SCALE_STEP * BRIGHTNESS_SCALE_STEP;

        uint8_t brightness = ((symbol_ptr >> i) & 0x01) * base_brightness;
        switch (colour)
        {
        case SK6805_COLOUR_RED:
            SK6805_SetColour(row, col*SK6805_NUM_LED_CELL + i, brightness, 0, 0);
            break;
        case SK6805_COLOUR_GREEN:
            SK6805_SetColour(row, col*SK6805_NUM_LED_CELL + i, 0, brightness, 0);
            break;
        case SK6805_COLOUR_BLUE:
            SK6805_SetColour(row, col*SK6805_NUM_LED_CELL + i, 0, 0, brightness);
            break;
        case SK6805_COLOUR_WHITE:
            SK6805_SetColour(row, col*SK6805_NUM_LED_CELL + i, brightness, brightness, brightness);
            break;
        case SK6805_COLOUR_OFF:
            SK6805_SetColour(row, col*SK6805_NUM_LED_CELL + i, 0, 0, 0);
            break;
        default:
            return;
        }

    }
}


HAL_StatusTypeDef SK6805_Update(void) {

    // Check if DMA still busy
    for (uint8_t row = 0; row < SK6805_NUM_ROW; row++){
        if (SK6805_DMA_COMPLETE_FLAG[row] == 0)
            return HAL_BUSY;
    }

    // DMA buffer index
    for (uint8_t i = 0; i < SK6805_RST_PERIOD; i++){
        for (uint8_t row = 0; row < SK6805_NUM_ROW; row++){
            SK6805_DMA_BUF[row][i] = 0;
        }
    }
    uint32_t bufIndex = SK6805_RST_PERIOD;

    for (uint8_t ledIndex = 0; ledIndex < SK6805_NUM_LED; ledIndex++){
        for (uint8_t bitIndex = 0; bitIndex < SK6805_BITS_PER_LED; bitIndex++){
            for (uint8_t row = 0; row < SK6805_NUM_ROW; row++){
                if ((SK6805_ARR[row][ledIndex].data >> (SK6805_BITS_PER_LED - bitIndex - 1)) & 0x01){
                    SK6805_DMA_BUF[row][bufIndex] = SK6805_HI;
                } else {
                    SK6805_DMA_BUF[row][bufIndex] = SK6805_LO;
                }
            }
            bufIndex++;
        }
    }

//    HAL_StatusTypeDef halStatus = HAL_TIM_PWM_Start_DMA(&htim3, TIM_CHANNEL_2, (uint32_t *)SK6805_DMA_BUF, SK6805_DMA_BUF_LEN);
    HAL_StatusTypeDef halStatus;

    // ROW 0 (TOP ROW)
    halStatus = HAL_TIM_PWM_Start_DMA(&htim16, TIM_CHANNEL_1, (uint32_t *)SK6805_DMA_BUF[2], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[0] = 0;
    } else {
        return halStatus;
    }

    // ROW 1 (MIDDLE ROW)
    halStatus = HAL_TIM_PWM_Start_DMA(&htim3,  TIM_CHANNEL_3, (uint32_t *)SK6805_DMA_BUF[1], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[1] = 0;
    } else {
        return halStatus;
    }

    // ROW 3 (BOTTOM ROW)
    halStatus = HAL_TIM_PWM_Start_DMA(&htim3,  TIM_CHANNEL_4, (uint32_t *)SK6805_DMA_BUF[0], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[2] = 0;
    } else {
        return halStatus;
    }
    return halStatus;
}


void SK6805_Callback(TIM_HandleTypeDef *htim){
    if (htim->Instance == TIM16){
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
            SK6805_DMA_COMPLETE_FLAG[0] = 1;
        }
    } else if (htim->Instance == TIM3){
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_3){
            SK6805_DMA_COMPLETE_FLAG[1] = 1;
        } else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_4){
            SK6805_DMA_COMPLETE_FLAG[2] = 1;
        }
    }
}
















