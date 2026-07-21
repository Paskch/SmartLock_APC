/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "ssd1306.h"
#include "ssd1306_fonts.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Valore PWM che mantiene il servo fermo */
#define SERVO_STOP         1500

/* Valore PWM per il movimento di apertura */
#define SERVO_OPEN_SPEED   1900

/* Valore PWM per il movimento di chiusura */
#define SERVO_CLOSE_SPEED  1100

/* Durata del movimento del servo in millisecondi */
#define SERVO_MOVE_TIME_MS 200

/* Soglia oltre la quale viene rilevata luce nella scatola */
#define LDR_ALARM_THRESHOLD 1000

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */

/* Stato della serratura: 0 = chiusa, 1 = aperta */
uint8_t lock_open = 0;

/* Stato del pulsante alla lettura precedente */
GPIO_PinState last_button_state = GPIO_PIN_RESET;

/* Istante dell'ultima pressione valida, usato per il debounce */
uint32_t last_button_time = 0;

/* Valore letto dal fotoresistore: da 0 a 4095 */
volatile uint32_t ldr_value = 0;

/* Stato attuale del buzzer */
GPIO_PinState buzzer_state = GPIO_PIN_RESET;

/* Istante dell'ultimo cambio di stato del buzzer */
uint32_t last_buzzer_toggle = 0;

/* Indica se il display OLED è stato rilevato */
volatile uint8_t oled_found = 0;

/*
 * Indirizzo I2C del display.
 * HAL utilizza l'indirizzo spostato di un bit.
 */
uint16_t oled_i2c_address = (0x3C << 1);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM4_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*
 * Test del servo:
 * a ogni pressione del pulsante USER alterna
 * apertura e chiusura della serratura.
 */
static void Test_Servo(void)
{
    /* Legge lo stato attuale del pulsante USER */
    GPIO_PinState current_button_state =
        HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin);

    /*
     * Rileva il fronte di pressione:
     * pulsante prima rilasciato e ora premuto.
     */
    if ((current_button_state == GPIO_PIN_SET) &&
        (last_button_state == GPIO_PIN_RESET))
    {
        /* Debounce: ignora pressioni distanti meno di 200 ms */
        if ((HAL_GetTick() - last_button_time) > 200)
        {
            /* Memorizza l'istante dell'ultima pressione valida */
            last_button_time = HAL_GetTick();

            if (lock_open == 0)
            {
                /* Avvia la rotazione nel verso di apertura */
                __HAL_TIM_SET_COMPARE(
                    &htim4,
                    TIM_CHANNEL_1,
                    SERVO_OPEN_SPEED
                );

                /* Mantiene il servo in movimento per il tempo stabilito */
                HAL_Delay(SERVO_MOVE_TIME_MS);

                /* Ferma il servo */
                __HAL_TIM_SET_COMPARE(
                    &htim4,
                    TIM_CHANNEL_1,
                    SERVO_STOP
                );

                /* Aggiorna lo stato della serratura: aperta */
                lock_open = 1;

                /* Spegne il LED rosso */
                HAL_GPIO_WritePin(
                    LD10_GPIO_Port,
                    LD10_Pin,
                    GPIO_PIN_RESET
                );

                /* Accende il LED verde */
                HAL_GPIO_WritePin(
                    LD6_GPIO_Port,
                    LD6_Pin,
                    GPIO_PIN_SET
                );
            }
            else
            {
                /* Avvia la rotazione nel verso di chiusura */
                __HAL_TIM_SET_COMPARE(
                    &htim4,
                    TIM_CHANNEL_1,
                    SERVO_CLOSE_SPEED
                );

                /* Mantiene il servo in movimento per il tempo stabilito */
                HAL_Delay(SERVO_MOVE_TIME_MS);

                /* Ferma il servo */
                __HAL_TIM_SET_COMPARE(
                    &htim4,
                    TIM_CHANNEL_1,
                    SERVO_STOP
                );

                /* Aggiorna lo stato della serratura: chiusa */
                lock_open = 0;

                /* Accende il LED rosso */
                HAL_GPIO_WritePin(
                    LD10_GPIO_Port,
                    LD10_Pin,
                    GPIO_PIN_SET
                );

                /* Spegne il LED verde */
                HAL_GPIO_WritePin(
                    LD6_GPIO_Port,
                    LD6_Pin,
                    GPIO_PIN_RESET
                );
            }
        }
    }

    /* Salva lo stato del pulsante per la prossima lettura */
    last_button_state = current_button_state;
}


/*--------------------------------------------------------------------------------------------------------*/


/*
 * Test del buzzer:
 * rimane acceso per mezzo secondo e spento per mezzo secondo.
 */
static void Test_Buzzer(void)
{
    /* Accende il buzzer */
    HAL_GPIO_WritePin(
        BUZZER_GPIO_Port,
        BUZZER_Pin,
        GPIO_PIN_SET
    );

    HAL_Delay(500);

    /* Spegne il buzzer */
    HAL_GPIO_WritePin(
        BUZZER_GPIO_Port,
        BUZZER_Pin,
        GPIO_PIN_RESET
    );

    HAL_Delay(500);
}



/*--------------------------------------------------------------------------------------------------------*/



/*
 * Test fotoresistore e buzzer:
 * se viene rilevata luce, il buzzer suona a intermittenza.
 */
static void Test_Photoresistor(void)
{
    /* Avvia una conversione ADC */
    HAL_ADC_Start(&hadc1);

    /* Attende il completamento della conversione */
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        /* Legge il valore del fotoresistore */
        ldr_value = HAL_ADC_GetValue(&hadc1);
    }

    /* Ferma l'ADC */
    HAL_ADC_Stop(&hadc1);

    if (ldr_value > LDR_ALARM_THRESHOLD)
    {
        /*
         * Con luce rilevata, cambia lo stato del buzzer
         * ogni 500 millisecondi.
         */
        if ((HAL_GetTick() - last_buzzer_toggle) >= 500)
        {
            last_buzzer_toggle = HAL_GetTick();

            if (buzzer_state == GPIO_PIN_RESET)
            {
                buzzer_state = GPIO_PIN_SET;
            }
            else
            {
                buzzer_state = GPIO_PIN_RESET;
            }

            HAL_GPIO_WritePin(
                BUZZER_GPIO_Port,
                BUZZER_Pin,
                buzzer_state
            );
        }
    }
    else
    {
        /* Al buio il buzzer rimane spento */
        buzzer_state = GPIO_PIN_RESET;

        HAL_GPIO_WritePin(
            BUZZER_GPIO_Port,
            BUZZER_Pin,
            GPIO_PIN_RESET
        );
    }

    /* Piccola pausa tra due letture */
    HAL_Delay(20);
}



/*--------------------------------------------------------------------------------------------------------*/



/*
 * Cerca il display agli indirizzi I2C normalmente
 * utilizzati dai moduli SSD1306: 0x3C e 0x3D.
 */
static uint8_t OLED_Detect(void)
{
    uint8_t address;

    for (address = 0x3C; address <= 0x3D; address++)
    {
        if (HAL_I2C_IsDeviceReady(
                &hi2c1,
                address << 1,
                3,
                100
            ) == HAL_OK)
        {
            oled_i2c_address = address << 1;
            return 1;
        }
    }

    return 0;
}


/*
 * Invia un comando al controller SSD1306.
 */
static void OLED_WriteCommand(uint8_t command)
{
    uint8_t data[2];

    /*
     * 0x00 indica che il byte successivo
     * deve essere interpretato come comando.
     */
    data[0] = 0x00;
    data[1] = command;

    HAL_I2C_Master_Transmit(
        &hi2c1,
        oled_i2c_address,
        data,
        2,
        100
    );
}


/*
 * Inizializza un display SSD1306 da 128 × 64 pixel.
 */
static void OLED_Init(void)
{
    /* Display spento durante la configurazione */
    OLED_WriteCommand(0xAE);

    /* Modalità di indirizzamento per pagine */
    OLED_WriteCommand(0x20);
    OLED_WriteCommand(0x02);

    /* Orientamento dello schermo */
    OLED_WriteCommand(0xA1);
    OLED_WriteCommand(0xC8);

    /* Linea iniziale e offset verticale */
    OLED_WriteCommand(0x40);
    OLED_WriteCommand(0xD3);
    OLED_WriteCommand(0x00);

    /* Multiplex per display alto 64 pixel */
    OLED_WriteCommand(0xA8);
    OLED_WriteCommand(0x3F);

    /* Frequenza interna del display */
    OLED_WriteCommand(0xD5);
    OLED_WriteCommand(0x80);

    /* Configurazione dei pin COM */
    OLED_WriteCommand(0xDA);
    OLED_WriteCommand(0x12);

    /* Contrasto */
    OLED_WriteCommand(0x81);
    OLED_WriteCommand(0x7F);

    /* Periodo di pre-carica */
    OLED_WriteCommand(0xD9);
    OLED_WriteCommand(0xF1);

    /* Livello VCOM */
    OLED_WriteCommand(0xDB);
    OLED_WriteCommand(0x40);

    /* Abilita il charge pump interno */
    OLED_WriteCommand(0x8D);
    OLED_WriteCommand(0x14);

    /* Visualizza il contenuto della RAM */
    OLED_WriteCommand(0xA4);

    /* Modalità normale: pixel acceso = bianco */
    OLED_WriteCommand(0xA6);

    /* Accende il display */
    OLED_WriteCommand(0xAF);
}


/*
 * Riempie tutto lo schermo con un determinato motivo.
 *
 * 0x00 = schermo spento
 * 0xFF = tutti i pixel accesi
 * 0xAA = righe alternate
 */
static void OLED_Fill(uint8_t pattern)
{
    uint8_t page;
    uint16_t column;
    uint8_t data[129];

    /*
     * 0x40 indica che i byte successivi
     * rappresentano dati grafici.
     */
    data[0] = 0x40;

    for (column = 1; column < 129; column++)
    {
        data[column] = pattern;
    }

    /* Il display 128 × 64 è diviso in 8 pagine */
    for (page = 0; page < 8; page++)
    {
        /* Seleziona la pagina */
        OLED_WriteCommand(0xB0 + page);

        /* Colonna iniziale */
        OLED_WriteCommand(0x00);
        OLED_WriteCommand(0x10);

        /* Invia i 128 byte della pagina */
        HAL_I2C_Master_Transmit(
            &hi2c1,
            oled_i2c_address,
            data,
            129,
            100
        );
    }
}


/*
 * Test del display OLED.
 */
static void Test_OLED(void)
{
    /* Attende l'accensione completa del display */
    HAL_Delay(100);

    if (OLED_Detect())
    {
        oled_found = 1;

        OLED_Init();

        /* Mostra righe alternate sul display */
        OLED_Fill(0xFF);
    }
    else
    {
        oled_found = 0;
    }
}




/*--------------------------------------------------------------------------------------------------------*/



/*
 * Test del display OLED tramite la libreria SSD1306.
 */
static void Test_OLED_Library(void)
{
    /* Attende la stabilizzazione del display */
    HAL_Delay(100);

    /* Inizializza il display OLED */
    ssd1306_Init();

    /* Cancella il buffer grafico */
    ssd1306_Fill(Black);

    /* Scrive il titolo */
    ssd1306_SetCursor(25, 2);
    ssd1306_WriteString(
        "SMART LOCK",
        Font_7x10,
        White
    );

    /* Scrive la richiesta del PIN */
    ssd1306_SetCursor(19, 20);
    ssd1306_WriteString(
        "INSERISCI PIN",
        Font_7x10,
        White
    );

    /* Visualizza un PIN di prova */
    ssd1306_SetCursor(42, 38);
    ssd1306_WriteString(
        "0000",
        Font_11x18,
        White
    );

    /* Trasferisce il buffer grafico sul display */
    ssd1306_UpdateScreen();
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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM4_Init();

  /* USER CODE BEGIN 2 */

  /*
   * Calibrazione dell'ADC per migliorare la precisione
   * delle misurazioni del fotoresistore.
   */
  if (HAL_ADCEx_Calibration_Start(
          &hadc1,
          ADC_SINGLE_ENDED
      ) != HAL_OK)
  {
      Error_Handler();
  }


  /*
   * Test del display tramite la libreria SSD1306.
   */
  Test_OLED_Library();



  /*
   * Avvio il PWM sul canale TIM4_CH1.
   * Questo serve per mandare il segnale di controllo al servo.
   */
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);

  /*
   * Servo fermo.
   * Nei servo a rotazione continua, 1500 non è una posizione centrale,
   * ma il comando di stop.
   */
  __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, SERVO_STOP);

  /*
   * Stato iniziale:
   * cassaforte chiusa → LED rosso acceso, LED verde spento.
   */
  HAL_GPIO_WritePin(LD10_GPIO_Port, LD10_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LD6_GPIO_Port, LD6_Pin, GPIO_PIN_RESET);

  /*
   * Buzzer spento.
   */
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  //Test_Servo();
	  //Test_Buzzer();
	  //Test_Photoresistor();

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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL12;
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.SamplingTime = ADC_SAMPLETIME_181CYCLES_5;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  hi2c1.Init.Timing = 0x00201D2B;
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
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 47;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 19999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, CS_I2C_SPI_Pin|LD4_Pin|LD3_Pin|LD5_Pin
                          |LD7_Pin|LD9_Pin|LD10_Pin|LD8_Pin
                          |LD6_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : DRDY_Pin MEMS_INT3_Pin MEMS_INT4_Pin MEMS_INT1_Pin
                           MEMS_INT2_Pin */
  GPIO_InitStruct.Pin = DRDY_Pin|MEMS_INT3_Pin|MEMS_INT4_Pin|MEMS_INT1_Pin
                          |MEMS_INT2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : CS_I2C_SPI_Pin LD4_Pin LD3_Pin LD5_Pin
                           LD7_Pin LD9_Pin LD10_Pin LD8_Pin
                           LD6_Pin */
  GPIO_InitStruct.Pin = CS_I2C_SPI_Pin|LD4_Pin|LD3_Pin|LD5_Pin
                          |LD7_Pin|LD9_Pin|LD10_Pin|LD8_Pin
                          |LD6_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : ENC_CLK_Pin ENC_DT_Pin */
  GPIO_InitStruct.Pin = ENC_CLK_Pin|ENC_DT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SPI1_SCK_Pin SPI1_MISO_Pin SPI1_MISOA7_Pin */
  GPIO_InitStruct.Pin = SPI1_SCK_Pin|SPI1_MISO_Pin|SPI1_MISOA7_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BUZZER_Pin */
  GPIO_InitStruct.Pin = BUZZER_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : DM_Pin DP_Pin */
  GPIO_InitStruct.Pin = DM_Pin|DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF14_USB;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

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
