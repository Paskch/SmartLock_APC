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
#include "smart_lock.h"
#include "encoder.h"
#include "ldr.h"
#include "outputs.h"
#include "servo.h"
#include "ui.h"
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

/*---------------------------------------------- TEST SERVO ----------------------------------------------*/

/* Stato della serratura: 0 = chiusa, 1 = aperta */
uint8_t lock_open = 0;

/* Stato del pulsante alla lettura precedente */
GPIO_PinState last_button_state = GPIO_PIN_RESET;

/* Istante dell'ultima pressione valida, usato per il debounce */
uint32_t last_button_time = 0;


/*-------------------------------------- TEST FOTORESISTORE E BUZZER -------------------------------------*/

/* Valore letto dal fotoresistore: da 0 a 4095 */
volatile uint32_t ldr_value = 0;

/* Stato attuale del buzzer */
GPIO_PinState buzzer_state = GPIO_PIN_RESET;

/* Istante dell'ultimo cambio di stato del buzzer */
uint32_t last_buzzer_toggle = 0;


/*--------------------------------------- TEST ROTAZIONE ENCODER ----------------------------------------*/

/* Valore selezionato tramite encoder: da 0 a 9 */
int8_t encoder_value = 0;

/*
 * Stato precedente dei due segnali dell'encoder.
 * Bit 1 = CLK, bit 0 = DT.
 */
uint8_t encoder_previous_state = 0;

/*
 * Accumula le transizioni valide.
 * Una rotazione completa richiede quattro transizioni.
 */
int8_t encoder_transition_count = 0;


/*------------------------------------- TEST PULSANTE SW ENCODER ----------------------------------------*/

/* Stato precedente del pulsante SW dell'encoder */
GPIO_PinState encoder_last_sw_state = GPIO_PIN_SET;

/* Istante dell'ultima pressione valida di SW */
uint32_t encoder_last_sw_time = 0;


/*------------------------------------------ TEST INSERIMENTO PIN ---------------------------------------*/

/* Cifre del PIN inserite tramite encoder */
uint8_t entered_pin[4] = {0, 0, 0, 0};

/* Posizione della cifra attualmente selezionata: da 0 a 3 */
uint8_t pin_position = 0;

/* Indica che tutte le quattro cifre sono state confermate */
uint8_t pin_complete = 0;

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




/*--------------------------------------------------------------------------------------------------------*/




/*
 * Legge la rotazione dell'encoder.
 *
 * Restituisce:
 *  1 = uno scatto in un verso
 * -1 = uno scatto nel verso opposto
 *  0 = nessuno scatto completo
 */
static int8_t Encoder_ReadStep(void)
{
    /*
     * Tabella delle transizioni valide.
     *
     *  1 = movimento in un verso
     * -1 = movimento nel verso opposto
     *  0 = transizione non valida o nessun movimento
     */
    static const int8_t transition_table[16] =
    {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0
    };

    uint8_t current_state;
    uint8_t transition;
    int8_t movement;

    /*
     * Legge lo stato attuale di CLK e DT.
     * Bit 1 = CLK, bit 0 = DT.
     */
    current_state =
        ((HAL_GPIO_ReadPin(
              ENC_CLK_GPIO_Port,
              ENC_CLK_Pin
          ) == GPIO_PIN_SET) << 1)
        |
        (HAL_GPIO_ReadPin(
             ENC_DT_GPIO_Port,
             ENC_DT_Pin
         ) == GPIO_PIN_SET);

    /*
     * Combina lo stato precedente e quello attuale
     * per identificare la transizione.
     */
    transition =
        (encoder_previous_state << 2) |
        current_state;

    movement = transition_table[transition];

    /* Memorizza lo stato corrente */
    encoder_previous_state = current_state;

    /* Accumula le transizioni valide */
    encoder_transition_count += movement;

    /* Uno scatto completo in un verso */
    if (encoder_transition_count >= 4)
    {
        encoder_transition_count = 0;
        return 1;
    }

    /* Uno scatto completo nel verso opposto */
    if (encoder_transition_count <= -4)
    {
        encoder_transition_count = 0;
        return -1;
    }

    /* Nessuno scatto completo */
    return 0;
}




/*--------------------------------------------------------------------------------------------------------*/




/*
 * Test della rotazione dell'encoder.
 * Riconosce la sequenza completa dei segnali CLK e DT
 * e mostra la cifra selezionata sul display OLED.
 */
static void Test_Encoder_Rotation(void)
{
    /*
     * Tabella delle transizioni dell'encoder.
     *
     *  1  = movimento in un verso
     * -1  = movimento nel verso opposto
     *  0  = transizione non valida o nessun movimento
     */
    static const int8_t transition_table[16] =
    {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0
    };

    uint8_t current_state;
    uint8_t transition;
    int8_t movement;
    uint8_t value_changed = 0;

    /*
     * Legge lo stato attuale di CLK e DT.
     * Bit 1 = CLK, bit 0 = DT.
     */
    current_state =
        ((HAL_GPIO_ReadPin(
              ENC_CLK_GPIO_Port,
              ENC_CLK_Pin
          ) == GPIO_PIN_SET) << 1)
        |
        (HAL_GPIO_ReadPin(
             ENC_DT_GPIO_Port,
             ENC_DT_Pin
         ) == GPIO_PIN_SET);

    /*
     * Combina lo stato precedente e quello attuale
     * per identificare la transizione effettuata.
     */
    transition =
        (encoder_previous_state << 2) |
        current_state;

    movement = transition_table[transition];

    /* Accumula solamente le transizioni valide */
    encoder_transition_count += movement;

    /*
     * Quattro transizioni valide corrispondono
     * a uno scatto completo dell'encoder.
     */
    if (encoder_transition_count >= 4)
    {
        encoder_transition_count = 0;
        encoder_value++;
        value_changed = 1;
    }
    else if (encoder_transition_count <= -4)
    {
        encoder_transition_count = 0;
        encoder_value--;
        value_changed = 1;
    }

    /* Mantiene il valore tra 0 e 9 */
    if (encoder_value > 9)
    {
        encoder_value = 0;
    }
    else if (encoder_value < 0)
    {
        encoder_value = 9;
    }

    /* Memorizza lo stato per la prossima lettura */
    encoder_previous_state = current_state;

    /*
     * Aggiorna l'OLED solamente quando è stato
     * completato uno scatto dell'encoder.
     */
    if (value_changed)
    {
        char encoder_text[2];

        encoder_text[0] = (char)('0' + encoder_value);
        encoder_text[1] = '\0';

        ssd1306_Fill(Black);

        ssd1306_SetCursor(25, 5);
        ssd1306_WriteString(
            "ENCODER",
            Font_11x18,
            White
        );

        ssd1306_SetCursor(56, 34);
        ssd1306_WriteString(
            encoder_text,
            Font_16x26,
            White
        );

        ssd1306_UpdateScreen();
    }
}




/*--------------------------------------------------------------------------------------------------------*/



/*
 * Test del pulsante SW dell'encoder.
 * Mostra sull'OLED se il pulsante viene premuto o rilasciato.
 */
static void Test_Encoder_SW(void)
{
    /* Legge lo stato attuale del pulsante */
    GPIO_PinState current_sw_state = HAL_GPIO_ReadPin(
        ENC_SW_GPIO_Port,
        ENC_SW_Pin
    );

    /*
     * Controlla se lo stato del pulsante è cambiato
     * e applica un debounce di 50 millisecondi.
     */
    if ((current_sw_state != encoder_last_sw_state) &&
        ((HAL_GetTick() - encoder_last_sw_time) >= 50))
    {
        /* Memorizza l'istante e il nuovo stato */
        encoder_last_sw_time = HAL_GetTick();
        encoder_last_sw_state = current_sw_state;

        /* Cancella il buffer grafico */
        ssd1306_Fill(Black);

        /* Scrive il titolo */
        ssd1306_SetCursor(25, 3);
        ssd1306_WriteString(
            "ENCODER",
            Font_11x18,
            White
        );

        if (current_sw_state == GPIO_PIN_RESET)
        {
            /* Pulsante premuto */
            ssd1306_SetCursor(25, 32);
            ssd1306_WriteString(
                "PREMUTO",
                Font_11x18,
                White
            );
        }
        else
        {
            /* Pulsante rilasciato */
            ssd1306_SetCursor(9, 32);
            ssd1306_WriteString(
                "RILASCIATO",
                Font_11x18,
                White
            );
        }

        /* Aggiorna fisicamente il display */
        ssd1306_UpdateScreen();
    }
}




/*--------------------------------------------------------------------------------------------------------*/



/*
 * Mostra sull'OLED il PIN in fase di inserimento.
 * La freccia indica la cifra attualmente selezionata.
 */
static void OLED_Show_PinEntry(void)
{
    char pin_text[5];
    uint8_t i;

    /*
     * Converte le quattro cifre del PIN
     * in una stringa terminata da '\0'.
     */
    for (i = 0; i < 4; i++)
    {
        pin_text[i] = (char)('0' + entered_pin[i]);
    }

    /*
     * Nella posizione corrente mostra il valore
     * selezionato tramite la rotazione dell'encoder.
     */
    pin_text[pin_position] = (char)('0' + encoder_value);

    /* Terminatore della stringa */
    pin_text[4] = '\0';

    /* Cancella il buffer grafico */
    ssd1306_Fill(Black);

    /* Titolo della schermata */
    ssd1306_SetCursor(22, 2);
    ssd1306_WriteString(
        "INSERISCI PIN",
        Font_7x10,
        White
    );

    /* Visualizza le quattro cifre */
    ssd1306_SetCursor(32, 18);
    ssd1306_WriteString(
        pin_text,
        Font_16x26,
        White
    );

    /*
     * Mostra una freccia sotto la cifra corrente.
     * Ogni cifra del font occupa 16 pixel.
     */
    ssd1306_SetCursor(
        36 + (pin_position * 16),
        50
    );

    ssd1306_WriteString(
        "^",
        Font_7x10,
        White
    );

    /* Aggiorna fisicamente il display */
    ssd1306_UpdateScreen();
}




/*--------------------------------------------------------------------------------------------------------*/



/*
 * Gestisce l'inserimento di un PIN di quattro cifre.
 *
 * Rotazione encoder:
 * modifica la cifra corrente da 0 a 9.
 *
 * Pressione di SW:
 * conferma la cifra e passa alla posizione successiva.
 */
static void Test_Pin_Entry(void)
{
    /*
     * Risultato della lettura dell'encoder:
     *
     *  1 = uno scatto in un verso
     * -1 = uno scatto nel verso opposto
     *  0 = nessuno scatto completo
     */
    int8_t encoder_step;

    /*
     * Indica se il contenuto dell'OLED
     * deve essere aggiornato.
     */
    uint8_t display_update = 0;

    /* Stato attuale del pulsante SW */
    GPIO_PinState current_sw_state;

    /*
     * Se il PIN è già stato completato,
     * non accetta altri comandi.
     */
    if (pin_complete)
    {
        return;
    }

    /*
     * Legge un eventuale scatto completo dell'encoder.
     */
    encoder_step = Encoder_ReadStep();

    /*
     * Rotazione in un verso:
     * aumenta la cifra corrente.
     */
    if (encoder_step > 0)
    {
        encoder_value++;

        /*
         * Dopo il valore 9 riparte da 0.
         */
        if (encoder_value > 9)
        {
            encoder_value = 0;
        }

        display_update = 1;
    }
    /*
     * Rotazione nel verso opposto:
     * diminuisce la cifra corrente.
     */
    else if (encoder_step < 0)
    {
        encoder_value--;

        /*
         * Prima del valore 0 riparte da 9.
         */
        if (encoder_value < 0)
        {
            encoder_value = 9;
        }

        display_update = 1;
    }

    /* Legge lo stato del pulsante SW */
    current_sw_state = HAL_GPIO_ReadPin(
        ENC_SW_GPIO_Port,
        ENC_SW_Pin
    );

    /*
     * Rileva un cambiamento del pulsante
     * applicando un debounce di 50 millisecondi.
     */
    if ((current_sw_state != encoder_last_sw_state) &&
        ((HAL_GetTick() - encoder_last_sw_time) >= 50))
    {
        /* Memorizza l'istante del cambiamento valido */
        encoder_last_sw_time = HAL_GetTick();

        /* Memorizza il nuovo stato del pulsante */
        encoder_last_sw_state = current_sw_state;

        /*
         * La conferma avviene soltanto sul fronte
         * di pressione: SW passa da alto a basso.
         */
        if (current_sw_state == GPIO_PIN_RESET)
        {
            /* Salva la cifra corrente nel PIN */
            entered_pin[pin_position] =
                (uint8_t)encoder_value;

            /* Passa alla cifra successiva */
            pin_position++;

            /*
             * Se sono state confermate quattro cifre,
             * il PIN è completo.
             */
            if (pin_position >= 4)
            {
                char completed_pin[5];
                uint8_t i;

                /* Segnala che il PIN è completo */
                pin_complete = 1;

                /*
                 * Converte le quattro cifre del PIN
                 * in una stringa terminata da '\0'.
                 */
                for (i = 0; i < 4; i++)
                {
                    completed_pin[i] =
                        (char)('0' + entered_pin[i]);
                }

                completed_pin[4] = '\0';

                /* Cancella il buffer grafico */
                ssd1306_Fill(Black);

                /* Mostra il titolo */
                ssd1306_SetCursor(22, 4);
                ssd1306_WriteString(
                    "PIN INSERITO",
                    Font_7x10,
                    White
                );

                /* Mostra il PIN completato */
                ssd1306_SetCursor(32, 25);
                ssd1306_WriteString(
                    completed_pin,
                    Font_16x26,
                    White
                );

                /* Aggiorna fisicamente il display */
                ssd1306_UpdateScreen();

                /*
                 * Termina la funzione per evitare
                 * ulteriori aggiornamenti dell'OLED.
                 */
                return;
            }

            /*
             * La nuova cifra parte da zero.
             */
            encoder_value = 0;

            /*
             * Azzera eventuali transizioni residue
             * accumulate durante la pressione.
             */
            encoder_transition_count = 0;

            display_update = 1;
        }
    }

    /*
     * Aggiorna l'OLED soltanto quando cambia
     * la cifra o viene confermata una posizione.
     */
    if (display_update)
    {
        OLED_Show_PinEntry();
    }
}



/*--------------------------------------------------------------------------------------------------------*/



/* TODO: implementare Reset_Pin_Entry() nella versione finale */



/*--------------------------------------------------------------------------------------------------------*/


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
  /* Initialize our modular subsystems (they will start timers/adc as needed) */
  SmartLock_Init();

  /* Start ADC interrupt-based sampling via SysTick-driven trigger (see HAL_SYSTICK_Callback)
     and the servo PWM is started inside Servo_Init() */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    SmartLock_Process();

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

  /*Configure GPIO pins : ENC_CLK_Pin ENC_DT_Pin ENC_SW_Pin */
    GPIO_InitStruct.Pin = ENC_CLK_Pin|ENC_DT_Pin;
    /* Use EXTI for encoder signals (both edges) */
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* Encoder switch on PC3: falling edge EXTI */
    GPIO_InitStruct.Pin = ENC_SW_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : B1_Pin */
    GPIO_InitStruct.Pin = B1_Pin;
    /* User button as EXTI0 (PA0) */
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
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
    /* Configure NVIC for EXTI lines used by encoder and user button */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_SetPriority(EXTI2_TSC_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI2_TSC_IRQn);
    HAL_NVIC_SetPriority(EXTI3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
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
/**
 * GPIO EXTI callback: forward to encoder and smart lock handlers
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == ENC_CLK_Pin || GPIO_Pin == ENC_DT_Pin) {
        Encoder_HandleEXTI(GPIO_Pin);
        int8_t d = Encoder_ConsumeDelta();
        if (d) SmartLock_EncoderRotate(d);
    } else if (GPIO_Pin == ENC_SW_Pin) {
        Encoder_HandleEXTI(GPIO_Pin);
        if (Encoder_ConsumeButton()) SmartLock_EncoderButton();
    } else if (GPIO_Pin == B1_Pin) {
        SmartLock_UserButton();
    }
}

/**
 * ADC conversion complete (interrupt)
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1) {
        uint32_t v = HAL_ADC_GetValue(hadc);
        LDR_ADC_Callback(v);
        SmartLock_LDR_Update((uint16_t)v);
    }
}

/**
 * SysTick callback: use it to trigger periodic ADC conversions (non-polling)
 */
void HAL_SYSTICK_Callback(void)
{
    static uint16_t ms_cnt = 0;
    ms_cnt++;
    /* every 200 ms start ADC conversion via interrupt */
    if (ms_cnt >= 200) {
        ms_cnt = 0;
        LDR_StartConversion_IT();
    }
}
#endif /* USE_FULL_ASSERT */
