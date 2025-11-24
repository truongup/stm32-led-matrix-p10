/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//#include "_font.h"
#include <stdio.h>
#include <string.h>
#include "_p10_full.h"
#include "RTC.h"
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
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim3;

/* USER CODE BEGIN PV */
RTC_Typedef DS3231;
/**
			        76543210-76543210-76543210-76543210 ----scan0
																								1 ----scan1
																								2 ----scan2
																								3
																								4
																								5
																								6
																								7 ----scan7
																								|
																								0 ----scan0
																								1 ----scan1
																								2
																								3
																								4
																								5
																								6
																								7 ----scan7
																								
method scan of PANELS P10 FULL COLOR is 1/8 ( each times scan 2 row)
*/
uint8_t buffer_display[COLOR_RGB][NUMBER_OF_ROW][NUMBER_OF_PANEL];
uint8_t buffer_display2[COLOR_RGB][NUMBER_OF_ROW][NUMBER_OF_PANEL];

uint8_t old_min = 0;
uint8_t flag_croll = 0;
uint32_t timeout = 0; 
uint32_t time_shift = 0;
uint32_t time_shift2 = 0;

uint8_t buff_day[50];
uint8_t buff_year[10];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
//#define SCROLL_DAY_MONTH 1
//#define CLEAR_DAY_MONTH    2
//#define SCROLL_YEAR      3

typedef enum{
	IDLE,
	SCROLL_DAY_MONTH,
	CLEAR_DAY_MONTH,
	SCROLL_YEAR,
	CLEAR_YEAR,
	SCROLL_STRING
}state_handletypdef;

state_handletypdef state;
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	static uint8_t count_row = 0; //this variable will enable row , total 16 row
	
	OE(1);  // off all panels led p10
	for(uint8_t count_panel = 0 ; count_panel < NUMBER_OF_PANEL ; count_panel++){
		send_data(buffer_display[INDICATE_RED][count_row][count_panel],
							buffer_display[INDICATE_GREEN][count_row][count_panel],
							buffer_display[INDICATE_BLUE][count_row][count_panel],
		
							buffer_display[INDICATE_RED][count_row+8][count_panel], 
							buffer_display[INDICATE_GREEN][count_row+8][count_panel], 
							buffer_display[INDICATE_BLUE][count_row+8][count_panel]);
	}
//countp_panel la so tam led moi tam la 8 cot
	enbale_row(count_row);
	
	LAT(0); LAT(1);//Latch data to 74hc595
	
	++count_row;
	if(count_row == 8) 
		count_row = 0; // it count to 7 because , each scan two class
}

void scroll_min(uint8_t pos){
		old_min = DS3231.date_time.min;
		if(old_min == 0) old_min = 59;
		else old_min--;
		uint8_t y = 0;
		if(!pos){ // scroll min % 10
			for( y = 0 ; y < 5 ; y++){
				
			  _led_matrix_clear(25, 32, 0, 8);
				_led_matrix_xy(25,y);
				_led_matrix_wchar((old_min%10)+48, BLUE);
//		    _led_matrix_update();
				 scroll_down();
				HAL_Delay(50);
			}
			
			for( ; y < 13 ; y++){
				_led_matrix_clear(25, 32, 0, 8); //18
				_led_matrix_xy(25, y - 12); // cuon tu tren xuong vi y - 12 ra vi tri y = 0;
				_led_matrix_wchar((DS3231.date_time.min%10)+48, BLUE);
				if( y < 7 ){
					_led_matrix_xy(25, y ); // cuon tu tren xuong vi y - 12 ra vi tri y = 0;
					_led_matrix_wchar((old_min%10)+48, BLUE);
				}
//				_led_matrix_update();
				 scroll_down();
				HAL_Delay(50);
			}
		}
		else{
			for( y = 0 ; y < 5 ; y++){
				
			  _led_matrix_clear(18, 32, 0, 8);
				_led_matrix_xy(18,y);
				_led_matrix_wchar((old_min/10)+48, BLUE);
				_led_matrix_wchar((old_min%10)+48, BLUE);
//		    _led_matrix_update();
				 scroll_down();
				HAL_Delay(50);
			}
			
			for( ; y < 13 ; y++){
				_led_matrix_clear(18, 32, 0, 8); //18
				_led_matrix_xy(18, y - 12); // cuon tu tren xuong vi y - 12 ra vi tri y = 0;
				_led_matrix_wchar((DS3231.date_time.min/10)+48, BLUE);
				_led_matrix_wchar((DS3231.date_time.min%10)+48, BLUE);
				if( y < 7 ){
					_led_matrix_xy(18, y ); // cuon tu tren xuong vi y - 12 ra vi tri y = 0;
					_led_matrix_wchar((old_min/10)+48, BLUE);
					_led_matrix_wchar((old_min%10)+48, BLUE);
				}
//				_led_matrix_update();
				 scroll_down();
				HAL_Delay(50);
			}
		}
	  old_min = DS3231.date_time.min;		
}

void scroll_day_month(){
	if(HAL_GetTick() - time_shift > 30){
				static  int8_t shift  = 32;
			
				_led_matrix_xy(shift,9);
				shift--;
		   _led_matrix_wstring((char *)buff_day,CYAN);
//			 _led_matrix_wstring_small((char *)buff_day,CYAN);
				if(shift < 1 ){
					shift = 32;
					state = CLEAR_DAY_MONTH;
				}				
				_led_matrix_update();
				time_shift = HAL_GetTick();
			}
}

void clear_day_month(){
	if( HAL_GetTick() - time_shift > 5000){
		static int8_t x = 32 ;
		static int8_t y = 8;
		if( HAL_GetTick() - time_shift2 > 50){
			while(y < 16){
				_led_matrix_setpx(x, y, 0);
				_led_matrix_update();
				y++;
			}
			y = 8 ; x--;
			time_shift2 = HAL_GetTick();
			if( x <= 0 ){
				x = 32;
				state = SCROLL_YEAR;
				time_shift = HAL_GetTick();
				return;
			}
		}
	}
}
void scroll_year(){
	if(HAL_GetTick() - time_shift > 30){
		static  int8_t shift  = -20;
			
				_led_matrix_xy(shift,8);
				shift++;
			 _led_matrix_clear(0,32,8,16);
			 _led_matrix_wstring_small((char *)buff_year,CYAN);
				if(shift > 4){
					shift = -20;
					state = CLEAR_YEAR;
				}				
				_led_matrix_update();
//				scroll_right_left();
				time_shift = HAL_GetTick();
	}
	
}
void clear_year(){
	if( HAL_GetTick() - time_shift > 5000){
		static int8_t x = 0 ;
		static int8_t y = 7;
		if( HAL_GetTick() - time_shift2 > 100){
			while(x < 32){
				_led_matrix_setpx(x, y, 0);
				_led_matrix_update();
				x++;
			}
			x = 0 ; y++;
			time_shift2 = HAL_GetTick();
			if( y >= 16 ){
				y = 8;
				state = SCROLL_STRING;
				time_shift = HAL_GetTick();
				return;
			}
		}
	}
}

void scroll_string(){
	if(HAL_GetTick() - time_shift2 >= 30){
		static uint8_t y = 20;
		_led_matrix_clear(0,32,8,16);
		_led_matrix_xy(8, y);
		_led_matrix_wstring("IOT",RED);
		y--;
		if( y <= 8 ){
			y = 20;
			state = 0;
			return;
		}
	 _led_matrix_update();
   time_shift2 = HAL_GetTick();
	}			
//	}
}


void effect_p10(){
	switch(state){
		case SCROLL_DAY_MONTH:
			scroll_day_month();
			break;
		
		case CLEAR_DAY_MONTH:
			clear_day_month();
			break;
		
		case SCROLL_YEAR:
			scroll_year();
			break;
		
		case CLEAR_YEAR:
			clear_year();
			break;
		
		case SCROLL_STRING:
			scroll_string();
			break;
		
		default:
			break;
	}
	
}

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
  MX_TIM3_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start_IT(&htim3);
	_led_matrix_init(32,16);
	RTC_Init(&DS3231, &hi2c1);
	
	
	
//	//write time to ds3231
//	DS3231.date_time.second = 10;
//	DS3231.date_time.min = 5;
//	DS3231.date_time.hour = 0;
//	DS3231.date_time.day = 0; // thu
//	DS3231.date_time.date = 9;
//	DS3231.date_time.month = 5;
//	DS3231.date_time.year = 23;
//	RTC_WriteTime(&DS3231, &DS3231.date_time);
	
	old_min = DS3231.date_time.min;
	//set begin start 
  _led_matrix_xy(0,0);
	_led_matrix_wchar((DS3231.date_time.hour/10)+48,BLUE);
	_led_matrix_wchar((DS3231.date_time.hour%10)+48,BLUE);
	_led_matrix_wchar(':',BLUE);
	_led_matrix_wchar((DS3231.date_time.min/10)+48,BLUE);
	_led_matrix_wchar((DS3231.date_time.min%10)+48,BLUE);
	
	_led_matrix_update();	
	

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)	
  {		
	  _led_matrix_xy(0,0);
		_led_matrix_wchar((DS3231.date_time.hour/10)+48,BLUE);
		_led_matrix_wchar((DS3231.date_time.hour%10)+48,BLUE);
		
		if(HAL_GetTick() - timeout >= 500){
			//user code blink 
			static uint8_t blink  = 0;
			if(blink) _led_matrix_wchar(':',BLUE);
			else _led_matrix_wchar(' ',BLUE);
			blink = !blink;
			
			//read and linked buffer ds3231
			RTC_ReadTime(&DS3231, &DS3231.date_time); //read time from DS3231
			sprintf((char *)buff_day,"%02d/%02d ",DS3231.date_time.date, DS3231.date_time.month);
			sprintf((char *)buff_year,"20%02d",DS3231.date_time.year);
			
			_led_matrix_update();
			timeout = HAL_GetTick();
		}
		
		if(old_min != DS3231.date_time.min){
			if(DS3231.date_time.min % 10 != 0) scroll_min(0);
			else scroll_min(1);
			state = SCROLL_DAY_MONTH;
		}
		effect_p10();

		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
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
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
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

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 71;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;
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
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_8|GPIO_PIN_9, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA0 PA1 PA2 PA3
                           PA4 PA5 PA6 PA7
                           PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB8 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_8|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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

#ifdef  USE_FULL_ASSERT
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
