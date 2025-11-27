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
#include "adc.h"
#include "dma.h"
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

const uint16_t BTN_HOLD_PERIOD = 100; // in 10ms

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
volatile TTT_Player playerAI = TTT_PLAYER_O;
volatile TTT_Player player = TTT_PLAYER_X;
volatile TTT_Player winner = TTT_PLAYER_NONE;


volatile uint32_t aiMove = 0;
volatile uint32_t aiMoveReady = 0;
volatile uint32_t aiMoveRequest = 0;

volatile uint32_t shadeEnabled = 1;


tsl_user_status_t tsl_status;


volatile uint32_t newButtonPress = 0;
volatile uint32_t newButtonHold = 0;
volatile uint8_t  newButtonData = 0;

volatile uint32_t randSeed;

uint32_t var = 0;
uint32_t isKeyPressed[SK6805_NUM_ROW*SK6805_NUM_COL] = {0};


void gameLoop(uint32_t newButtonPress, uint32_t newButtonHold);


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
  MX_TIM2_Init();
  MX_TIM14_Init();
  MX_ADC_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start_IT(&htim14);
  HAL_ADC_Start(&hadc);

  tsl_user_Init();
  SK6805_Init();


  board_ptr = TTT_InitBoard();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    if (aiMoveRequest == 1 && aiMoveReady == 0){

        // Start ADC Conv
        HAL_ADC_Start(&hadc);
        // Poll ADC1 Perihperal & TimeOut = 1mSec
        HAL_ADC_PollForConversion(&hadc, 1);
        // Read The ADC Conversion Result & Map It To PWM DutyCycle
        randSeed = HAL_ADC_GetValue(&hadc);

        aiMove = TTT_GetBestMove(board_ptr, player, randSeed);
        HAL_Delay(100);
        aiMoveReady = 1;
    }

    if (newButtonData)
    {
        gameLoop(newButtonPress, newButtonHold);
        newButtonPress = 0;
        newButtonHold = 0;
        newButtonData = 0;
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI14|RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSI14State = RCC_HSI14_ON;
  RCC_OscInitStruct.HSI14CalibrationValue = 16;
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
}

/* USER CODE BEGIN 4 */

void gameLoop(uint32_t newButtonPress, uint32_t newButtonHold){

    winner = TTT_CheckWinner(board_ptr);
    static uint8_t displayWinner = 0;


    if (newButtonHold) {

        if (newButtonHold & (UINT32_C(1) << 0)){           // Player v Player Button
            playerAI = TTT_PLAYER_NONE;
        } else if (newButtonHold & (UINT32_C(1) << 3)){    // Player v AI Button
            playerAI = TTT_PLAYER_O;
        } else if (newButtonHold & (UINT32_C(1) << 6)){    // Swap Plaer Button
            if (playerAI != TTT_PLAYER_NONE)
                playerAI = (playerAI == TTT_PLAYER_X ? TTT_PLAYER_O : TTT_PLAYER_X);
        } else {
            shadeEnabled = !shadeEnabled;
        }

        displayWinner = 0;
        TTT_InitBoard();
        player = TTT_PLAYER_X;
        return;
    }


    if (winner){
        if (displayWinner == 0){
            displayWinner = 1;
        } else if (displayWinner == 1 && newButtonPress) {
            displayWinner = 0;
            TTT_InitBoard();
            player = TTT_PLAYER_X;
        }
        return;
    }

    if (player == playerAI)
    {
        if (aiMoveRequest == 0){
            aiMoveRequest = 1;
        }

        else if (aiMoveReady == 1){
            if (TTT_PlayMove(board_ptr, playerAI, aiMove) != TTT_STATUS_OK){
                Error_Handler();
            }
            player = (player == TTT_PLAYER_X ? TTT_PLAYER_O : TTT_PLAYER_X);
            aiMoveReady = 0;
            aiMoveRequest = 0;
        }
        return;
    }

    if (player != playerAI && newButtonPress){
        for (int c = 0; c < TTT_NUM_CELL; c++){
            if (newButtonPress & (UINT32_C(1) << c)){
                if (TTT_PlayMove(board_ptr, player, c) == TTT_STATUS_OK){
                    player = (player == TTT_PLAYER_X) ? TTT_PLAYER_O : TTT_PLAYER_X;
                    break;
                }
            }
        }
    }
}




uint32_t checkButtonPress(void){

    uint32_t newButtonPress = 0;

    for (int cell = 0; cell < SK6805_NUM_CELL ; cell++){

        TSL_StateId_enum_T buttonState = MyTKeysB[cell].p_Data->StateId;

        if (buttonState == TSL_STATEID_DETECT && isKeyPressed[cell] == 0){ // New button press detection

            isKeyPressed[cell] = 1;

            // Use bits to return the new button presses
            newButtonPress |= (UINT32_C(1) << cell);


        } else if (buttonState == TSL_STATEID_DETECT && isKeyPressed[cell] >= 1){ // Button hold detection

            if (isKeyPressed[cell] == UINT16_MAX){
                isKeyPressed[cell] =  UINT16_MAX;
            } else {
                isKeyPressed[cell] += 1;
            }

        } else if (buttonState == TSL_STATEID_RELEASE){ // Button release detection

            isKeyPressed[cell] = 0;

        }
    }

    return newButtonPress;
}


uint32_t checkButtonHold(void){

    uint32_t newButtonHold = 0;

    for (int cell = 0; cell < SK6805_NUM_CELL ; cell++){
        if (isKeyPressed[cell] == BTN_HOLD_PERIOD)
            newButtonHold |= (UINT32_C(1) << cell);
    }

    return newButtonHold;
}



void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
    SK6805_Callback(htim);
}

int anim_counter = 0;
void TTT_UpdateLED(){
    /*
     * Updates LED Buffer based on the current state of the game
     */
    if (winner){
        for (int cell = 0; cell < 9; cell++){
            if (board_ptr->flat[cell] == TTT_SYM_EMPTY)
                SK6805_SetCell(TTT_SYM_WIN, cell/3, cell%3, anim_counter, player, shadeEnabled);
            else if (board_ptr->flat[cell] > 0)
                SK6805_SetCell(TTT_SYM_X3, cell/3, cell%3, anim_counter, player, shadeEnabled);
            else
                SK6805_SetCell(TTT_SYM_O3, cell/3, cell%3, anim_counter, player, shadeEnabled);
        }
    } else {
        for (int cell = 0; cell < 9; cell++){
            SK6805_SetCell(board_ptr->flat[cell], cell/3, cell%3, anim_counter, player, shadeEnabled);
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
    else if (htim->Instance == TIM14)
    {
        tsl_status = tsl_user_Exec_IT();
        if (tsl_status == TSL_USER_STATUS_BUSY){
            var++;
        } else {
            newButtonPress = checkButtonPress();
            newButtonHold  = checkButtonHold();
            newButtonData = 1;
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
