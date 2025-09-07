/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "touchsensing.h"
#include "tsc.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "SK6805.h"
#include "tactictoe.h"
#include "tactictoe_states.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */




/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
TTT_BoardState* board_ptr;
TTT_Player player = TTT_PLAYER_X;

uint32_t var = 0;
const uint8_t BRIGHTNESS = 20;
uint8_t isKeyPressed[SK6805_NUM_ROW*SK6805_NUM_COL] = {0};

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TSC_Init();
  MX_TOUCHSENSING_Init();
  MX_TIM3_Init();
  MX_TIM16_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */

  tsl_user_status_t tsl_status;

  HAL_TIM_Base_Start_IT(&htim2);
  tsl_user_Init();
  SK6805_Init();


  board_ptr = TTT_InitBoard();

  uint8_t displayWinner = 0;


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    tsl_status = tsl_user_Exec_IT();

    if (tsl_status == TSL_USER_STATUS_BUSY)
    {
        var++;
    }

    if (tsl_status != TSL_USER_STATUS_BUSY){
        uint8_t newUpdate = 0;

        for (int row = 0; row < SK6805_NUM_ROW; row++){
            for (int col = 0; col < SK6805_NUM_COL; col++){
                int keyIndex = row*3 + col;
                if (MyTKeysB[keyIndex].p_Data->StateId == TSL_STATEID_DETECT && isKeyPressed[keyIndex] == 0){

                    if (TTT_PlayMove(player, keyIndex) == TTT_STATUS_OK){

                        newUpdate = 1;
                        isKeyPressed[keyIndex] = 1;

                        if (player == TTT_PLAYER_X){
                            player = TTT_PLAYER_O;
                        } else {
                            player = TTT_PLAYER_X;
                        }

                    } else {
//                        SK6805_SetCell('0', SK6805_COLOUR_WHITE, row, col);
//                        newUpdate = 1;
                        isKeyPressed[keyIndex] = 1;
                    }

                } else if(MyTKeysB[keyIndex].p_Data->StateId == TSL_STATEID_RELEASE){
                    isKeyPressed[keyIndex] = 0;
                }
            }
        }

        if (newUpdate == 1){
            TTT_Player winner = TTT_CheckWinner();
            if (winner){
                if (!displayWinner)
                    displayWinner = 1;
                else {
                    displayWinner = 0;
                    TTT_InitBoard();
                    player = TTT_PLAYER_X;
                }
            } else {
                if (player == TTT_PLAYER_O)
                {
                    uint8_t bestMove = TTT_GetBestMove(board_ptr, player);
                    if (TTT_PlayMove(TTT_PLAYER_O, bestMove) == TTT_STATUS_OK){
                        player = TTT_PLAYER_X;
                        newUpdate = 1;
                    }
                }
            }
        }
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
    SK6805_Callback(htim);
}

int anim_counter = 0;
void TTT_UpdateLED(){
    /*
     * Updates LED Buffer based on the current state of the game
     */
    TTT_Player winner = TTT_CheckWinner();
    if (winner){
        for (int cell = 0; cell < 9; cell++){
            if (board_ptr->flat[cell] == TTT_SYM_EMPTY)
                SK6805_SetCell(TTT_SYM_WIN, cell/3, cell%3, anim_counter, player);
            else if (board_ptr->flat[cell] > 0)
                SK6805_SetCell(TTT_SYM_X3, cell/3, cell%3, anim_counter, player);
            else
                SK6805_SetCell(TTT_SYM_O3, cell/3, cell%3, anim_counter, player);
        }
    } else {
        for (int cell = 0; cell < 9; cell++){
            SK6805_SetCell(board_ptr->flat[cell], cell/3, cell%3, anim_counter, player);
        }
    }
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        TTT_UpdateLED();
        SK6805_Update();
        anim_counter++;
        if (anim_counter > 5){
            anim_counter = 0;
        }
    }
}




/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
