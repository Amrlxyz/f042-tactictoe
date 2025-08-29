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
#include "touchsensing.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef union {

    struct {
      uint8_t b;
      uint8_t r;
      uint8_t g;
    } colour;

    uint32_t data;

} SK6805_LED_DATA;

const uint8_t SK6805_SYM_X[] = {1, 1, 1, 1, 1};
const uint8_t SK6805_SYM_O[] = {1, 1, 0, 1, 1};
const uint8_t SK6805_SYM_EMPTY[] = {0, 0, 0, 0, 0};

typedef enum {
    SK6805_COLOUR_RED,
    SK6805_COLOUR_GREEN,
    SK6805_COLOUR_BLUE,
    SK6805_COLOUR_WHITE
} SK6805_Colours;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define SK6805_NUM_LED          15
#define SK6805_NUM_LED_CELL     5
#define SK6805_NUM_ROW          3
#define SK6805_NUM_COL          3
#define SK6805_HI               29 // 0.6 us (0.6us / 1.25us * 60 = 29)
#define SK6805_LO               14 // 0.3 us (0.3us / 1.25us * 60 = 14)
#define SK6805_RST_PERIOD       64 // 80 us
#define SK6805_BITS_PER_LED     24 // Bit order: G7...G0 R7...R0 B7...B0
#define SK6805_DMA_BUF_LEN      ((SK6805_BITS_PER_LED * SK6805_NUM_LED) + SK6805_RST_PERIOD * 2) // in bits

SK6805_LED_DATA     SK6805_ARR[SK6805_NUM_ROW][SK6805_NUM_LED] = {0};
uint8_t             SK6805_DMA_BUF[SK6805_NUM_ROW][SK6805_DMA_BUF_LEN] = {0};

volatile uint8_t    SK6805_DMA_COMPLETE_FLAG[SK6805_NUM_ROW] = {0};

uint8_t SK6805_Brightness = 10;

uint8_t keyStatus[SK6805_NUM_COL*SK6805_NUM_ROW] = {0};

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim16;
DMA_HandleTypeDef hdma_tim3_ch3;
DMA_HandleTypeDef hdma_tim3_ch4_up;
DMA_HandleTypeDef hdma_tim16_ch1_up;

TSC_HandleTypeDef htsc;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TSC_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM16_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */


void SK6805_Init(void){

    for (int i = 0; i < SK6805_DMA_BUF_LEN; i++){
        for (int row = 0; row < SK6805_NUM_ROW; row++){
            SK6805_DMA_BUF[row][i] = 0;
        }
    }

//    // Set flag as ready
//    SK6805_DMA_COMPLETE_FLAG1 = 1;
//    SK6805_DMA_COMPLETE_FLAG2 = 1;
//    SK6805_DMA_COMPLETE_FLAG3 = 1;
}

void SK6805_SetColour(uint8_t row, uint8_t index, uint8_t r, uint8_t g, uint8_t b){
    SK6805_ARR[row][index].colour.r = r;
    SK6805_ARR[row][index].colour.g = g;
    SK6805_ARR[row][index].colour.b = b;
}


void SK6805_SetCell(char sym, SK6805_Colours colour, uint8_t row, uint8_t col)
{
    const uint8_t *symbol_ptr;

    switch (sym)
    {
    case 'x':
        symbol_ptr = SK6805_SYM_X;
        break;
    case 'o':
        symbol_ptr = SK6805_SYM_O;
        break;
    case '0':
        symbol_ptr = SK6805_SYM_EMPTY;
        break;
    default:
        return;
    }

    for (int i = 0; i < SK6805_NUM_LED_CELL; i++)
    {
        uint8_t brightness = symbol_ptr[i] * SK6805_Brightness;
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
        default:
            return;
        }

    }
}



HAL_StatusTypeDef SK6805_Update(void) {

//    if (!SK6805_DMA_COMPLETE_FLAG1) {
//        return HAL_BUSY;
//    }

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

    halStatus = HAL_TIM_PWM_Start_DMA(&htim16, TIM_CHANNEL_1, (uint32_t *)SK6805_DMA_BUF[2], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[0] = 0;
    } else {
        return halStatus;
    }
    halStatus = HAL_TIM_PWM_Start_DMA(&htim3,  TIM_CHANNEL_3, (uint32_t *)SK6805_DMA_BUF[1], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[1] = 0;
    } else {
        return halStatus;
    }
    halStatus = HAL_TIM_PWM_Start_DMA(&htim3,  TIM_CHANNEL_4, (uint32_t *)SK6805_DMA_BUF[0], SK6805_DMA_BUF_LEN);
    if (halStatus == HAL_OK){
        SK6805_DMA_COMPLETE_FLAG[2] = 0;
    } else {
        return halStatus;
    }
    return halStatus;
}


void SK6805_Callback(){
//    HAL_TIM_PWM_Stop_DMA(&htim16, TIM_CHANNEL_1);
//    HAL_TIM_PWM_Stop_DMA(&htim3, TIM_CHANNEL_3);
//    HAL_TIM_PWM_Stop_DMA(&htim3, TIM_CHANNEL_4);
}


void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
    SK6805_DMA_COMPLETE_FLAG[0] = 1;
}


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint32_t var = 0;
const uint8_t BRIGHTNESS = 20;
uint8_t BRIGHTNESSR = 0;
uint8_t BRIGHTNESSG = 0;
uint8_t BRIGHTNESSB = 0;

uint8_t present[SK6805_NUM_ROW*SK6805_NUM_COL] = {0};
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

    tsl_user_status_t tsl_status;
    uint8_t player = 'x';
    SK6805_Colours playerColour = SK6805_COLOUR_RED;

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
  /* USER CODE BEGIN 2 */

  tsl_user_Init();

  SK6805_Init();





//  uint8_t statusR = 0;
//  uint8_t statusG = 0;
//  uint8_t statusB = 0;
//
////  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
////  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
////  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
//
////  int32_t CH1_DC = 0;
////  uint8_t increasing = 1;
//
//  void updatesk(){
//      for (int led = 0; led < SK6805_NUM_LED; led++){
//          SK6805_SetColour(led, BRIGHTNESSR, BRIGHTNESSB, BRIGHTNESSG);
//      }
//      SK6805_Update();
//  }


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

//      if (BRIGHTNESS >= 25) increasing = 0;
//      else if (BRIGHTNESS == 1) increasing = 1;
//
//      if (increasing){
//          BRIGHTNESS++;
//      } else {
//          BRIGHTNESS--;
//      }

      tsl_status = tsl_user_Exec_IT();

      if (tsl_status == TSL_USER_STATUS_BUSY)
      {
          var++;
      }




      if (tsl_status != TSL_USER_STATUS_BUSY)
      {
          uint8_t newUpdate = 0;


          for (int row = 0; row < SK6805_NUM_ROW; row++){
              for (int col = 0; col < SK6805_NUM_COL; col++){
                  int keyIndex = row*3 + col;
                  if(MyTKeysB[keyIndex].p_Data->StateId == TSL_STATEID_DETECT && present[keyIndex] == 0){
                      if (keyStatus[keyIndex] == 0){
                          keyStatus[keyIndex] = 1;
                          SK6805_SetCell(player, playerColour, row, col);
                          newUpdate = 1;
                          present[keyIndex] = 1;

                          if (player == 'x'){
                              player = 'o';
                              playerColour = SK6805_COLOUR_BLUE;
                          } else {
                              player = 'x';
                              playerColour = SK6805_COLOUR_RED;
                          }

                      } else if (keyStatus[keyIndex] == 1) {
                          keyStatus[keyIndex] = 0;
                          SK6805_SetCell('0', SK6805_COLOUR_WHITE, row, col);
                          newUpdate = 1;
                          present[keyIndex] = 1;
                      }
                  }
                  else if(MyTKeysB[keyIndex].p_Data->StateId == TSL_STATEID_RELEASE)
                  {
                      present[keyIndex] = 0;
                  }
              }
          }

          if(newUpdate == 1){
              SK6805_Update();
          }

//          HAL_Delay(10);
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

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00100001;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }

  /** I2C Fast mode Plus enable
  */
  __HAL_SYSCFG_FASTMODEPLUS_ENABLE(I2C_FASTMODEPLUS_I2C1);
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 60-1;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM16 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM16_Init(void)
{

  /* USER CODE BEGIN TIM16_Init 0 */

  /* USER CODE END TIM16_Init 0 */

  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM16_Init 1 */

  /* USER CODE END TIM16_Init 1 */
  htim16.Instance = TIM16;
  htim16.Init.Prescaler = 0;
  htim16.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim16.Init.Period = 60-1;
  htim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim16.Init.RepetitionCounter = 0;
  htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim16) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim16) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim16, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim16, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM16_Init 2 */

  /* USER CODE END TIM16_Init 2 */
  HAL_TIM_MspPostInit(&htim16);

}

/**
  * @brief TSC Initialization Function
  * @param None
  * @retval None
  */
static void MX_TSC_Init(void)
{

  /* USER CODE BEGIN TSC_Init 0 */

  /* USER CODE END TSC_Init 0 */

  /* USER CODE BEGIN TSC_Init 1 */

  /* USER CODE END TSC_Init 1 */

  /** Configure the TSC peripheral
  */
  htsc.Instance = TSC;
  htsc.Init.CTPulseHighLength = TSC_CTPH_2CYCLES;
  htsc.Init.CTPulseLowLength = TSC_CTPL_2CYCLES;
  htsc.Init.SpreadSpectrum = DISABLE;
  htsc.Init.SpreadSpectrumDeviation = 1;
  htsc.Init.SpreadSpectrumPrescaler = TSC_SS_PRESC_DIV1;
  htsc.Init.PulseGeneratorPrescaler = TSC_PG_PRESC_DIV4;
  htsc.Init.MaxCountValue = TSC_MCV_8191;
  htsc.Init.IODefaultMode = TSC_IODEF_OUT_PP_LOW;
  htsc.Init.SynchroPinPolarity = TSC_SYNC_POLARITY_FALLING;
  htsc.Init.AcquisitionMode = TSC_ACQ_MODE_NORMAL;
  htsc.Init.MaxCountInterrupt = DISABLE;
  htsc.Init.ChannelIOs = TSC_GROUP1_IO2|TSC_GROUP1_IO3|TSC_GROUP1_IO4|TSC_GROUP2_IO2
                    |TSC_GROUP2_IO3|TSC_GROUP2_IO4|TSC_GROUP5_IO2|TSC_GROUP5_IO3
                    |TSC_GROUP5_IO4;
  htsc.Init.ShieldIOs = 0;
  htsc.Init.SamplingIOs = TSC_GROUP1_IO1|TSC_GROUP2_IO1|TSC_GROUP5_IO1;
  if (HAL_TSC_Init(&htsc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TSC_Init 2 */

  /* USER CODE END TSC_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel2_3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_3_IRQn);
  /* DMA1_Channel4_5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_5_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
