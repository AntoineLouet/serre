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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "adc_serre.h"
#include "tmp235.h"
#include "ventilateur.h"
#include "capteur_humidite.h"
#include "pompe.h"
#include "suivi_humidite.h"
#include "arrosage.h"
#include "lcd_hd44780.h"
#include "bouton.h"
#include "ihm.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define POMPE_TEST_DEMARRAGE      1U     /* 1 = test de la pompe au démarrage, 0 = désactivé */
#define POMPE_TEST_DUREE_MS       1000U  /* durée du test de câblage                         */
#define LED_PERIODE_MS            500U   /* clignotement = programme vivant                  */
#define VREF_MV                   3300U  /* tension de référence de l'ADC (3,3 V Nucleo)     */
#define PERIODE_TEMP_MS           1000U  /* intervalle entre deux mesures de température     */
#define SEUIL_VENTILO_MARCHE      270    /* 27,0 °C : le ventilateur démarre                 */
#define SEUIL_VENTILO_ARRET       250    /* 25,0 °C : le ventilateur s'arrête                */
#define PERIODE_BOUTONS_MS        10U    /* lecture des deux boutons                         */
#define PERIODE_LCD_MS            100U   /* rafraîchissement de l'écran                      */
#define POMPE_MANUEL_DUREE_MAX_MS 10000U /* sécurité : pompe forcée en marche 10 s maximum   */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static TMP235_HandleTypeDef capteur_temp;   /* capteur de température sur A1 (PA1) */
static VENTILO_HandleTypeDef ventilo;      /* ventilateur : voie 1 de la MotoDriver2 */

/* Écran LCD 2x16 (HD44780, 4 bits) : brochage dans lcd_hd44780.h */
static LCD_HandleTypeDef lcd =
{
  .rs = { LCD_RS_GPIO_Port, LCD_RS_Pin },
  .e  = { LCD_E_GPIO_Port,  LCD_E_Pin  },
  .d  = { { LCD_D4_GPIO_Port, LCD_D4_Pin }, { LCD_D5_GPIO_Port, LCD_D5_Pin },
          { LCD_D6_GPIO_Port, LCD_D6_Pin }, { LCD_D7_GPIO_Port, LCD_D7_Pin } },
};
static BOUTON_HandleTypeDef bouton_selection;   /* A6 : choisit ventilo ou pompe */
static BOUTON_HandleTypeDef bouton_action;      /* A7 : change le mode           */
static IHM_Etat ihm;                            /* modes auto / manuel           */
static int16_t derniere_temperature = 0;        /* dixièmes de °C                */
static uint8_t temperature_valide = 0U;         /* 1 après la 1re mesure réussie */
static uint32_t debut_pompe_manuelle = 0U;      /* instant du MANUEL MARCHE (ms) */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */
static void Reguler_Ventilo(int16_t t_dixiemes);
static void Suivi_Temperature(void);
static void Gerer_Boutons(void);
static void Appliquer_Mode_Ventilo(void);
static void Appliquer_Mode_Pompe(void);
static void Surveiller_Pompe_Manuelle(void);
static void Rafraichir_Lcd(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  /* ADC partagé : vérification de la configuration + calibration */
  if (ADC_Serre_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /* Température (TMP235 sur A1) et ventilateur (MotoDriver2, voie 1) */
  TMP235_Init(&capteur_temp, &hadc1, ADC_CHANNEL_1, VREF_MV);
  VENTILO_Init(&ventilo, VENTILO_IN1_GPIO_Port, VENTILO_IN1_Pin,
               VENTILO_IN2_GPIO_Port, VENTILO_IN2_Pin);

  /* Capteur d'humidité + automate d'arrosage + affichage UART (pompe à l'arrêt) */
  suivi_humidite_init(&hadc1, &huart2);

  /* Écran et boutons : tout démarre en mode AUTO */
  /* A5 = PA11 fournit le 3,3 V du module boutons (pull-ups) : niveau haut permanent */
  HAL_GPIO_WritePin(BTN_VCC_GPIO_Port, BTN_VCC_Pin, GPIO_PIN_SET);
  BOUTON_Init(&bouton_selection, BTN_SELECTION_GPIO_Port, BTN_SELECTION_Pin);
  BOUTON_Init(&bouton_action, BTN_ACTION_GPIO_Port, BTN_ACTION_Pin);
  ihm = IHM_EtatInitial();
  if (LCD_Init(&lcd) != HAL_OK)
  {
    Error_Handler();
  }
  (void)LCD_EcrireLigne(&lcd, 0U, "Serre connectee");
  (void)LCD_EcrireLigne(&lcd, 1U, "Demarrage...");

#if ARROSAGE_MODE_BANC
  {
    static const char banc_msg[] = "*** MODE BANC : la pompe s'active quand le capteur est dans l'EAU (a remettre a 0 avant la demo) ***\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)banc_msg, sizeof banc_msg - 1U, 200);
  }
#endif

#if POMPE_TEST_DEMARRAGE
  /* Test de câblage : la pompe tourne brièvement au démarrage */
  {
    static const char test_msg[] = "Test pompe (1 s)...\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)test_msg, sizeof test_msg - 1U, 100);
  }
  pompe_marche();
  HAL_Delay(POMPE_TEST_DUREE_MS);
  pompe_arret();
#endif
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    static uint32_t dernier_clignotement = 0;

    /* Humidité du sol : mesure, régulation de la pompe et affichage (non bloquant) */
    suivi_humidite_tache();

    /* Température : mesure, régulation du ventilateur et affichage (non bloquant) */
    Suivi_Temperature();

    /* Boutons (modes auto / manuel) puis écran LCD (non bloquants) */
    Gerer_Boutons();
    Rafraichir_Lcd();

    /* LED = programme vivant (sans bloquer la boucle) */
    if (HAL_GetTick() - dernier_clignotement >= LED_PERIODE_MS)
    {
      dernier_clignotement = HAL_GetTick();
      HAL_GPIO_TogglePin(LD3_GPIO_Port, LD3_Pin);
    }
  }                                                 /* ferme le while(1) : NE PAS SUPPRIMER */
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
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
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_79CYCLES_5;
  hadc1.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_1CYCLE_5;
  hadc1.Init.OversamplingMode = DISABLE;
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, POMPE_IN3_Pin|POMPE_IN4_Pin|LCD_RS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BTN_VCC_GPIO_Port, BTN_VCC_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_E_Pin|VENTILO_IN2_Pin|LCD_D7_Pin|LCD_D6_Pin
                          |LCD_D5_Pin|VENTILO_IN1_Pin|LCD_D4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : T_NRST_Pin */
  GPIO_InitStruct.Pin = T_NRST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(T_NRST_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : POMPE_IN3_Pin */
  GPIO_InitStruct.Pin = POMPE_IN3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(POMPE_IN3_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : POMPE_IN4_Pin */
  GPIO_InitStruct.Pin = POMPE_IN4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(POMPE_IN4_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_SELECTION_Pin BTN_ACTION_Pin */
  GPIO_InitStruct.Pin = BTN_SELECTION_Pin|BTN_ACTION_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_VCC_Pin (alimente le module Grove Dual Button) */
  GPIO_InitStruct.Pin = BTN_VCC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BTN_VCC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_RS_Pin */
  GPIO_InitStruct.Pin = LCD_RS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LCD_RS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD3_Pin */
  GPIO_InitStruct.Pin = LD3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD3_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_E_Pin VENTILO_IN2_Pin LCD_D7_Pin LCD_D6_Pin
                           LCD_D5_Pin VENTILO_IN1_Pin LCD_D4_Pin */
  GPIO_InitStruct.Pin = LCD_E_Pin|VENTILO_IN2_Pin|LCD_D7_Pin|LCD_D6_Pin
                          |LCD_D5_Pin|VENTILO_IN1_Pin|LCD_D4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/**
  * @brief  Régulation tout-ou-rien du ventilateur, avec hystérésis.
  * @note   Entre les deux seuils, le ventilateur garde son état.
  * @param  t_dixiemes température mesurée, en dixièmes de °C
  */
static void Reguler_Ventilo(int16_t t_dixiemes)
{
  if (t_dixiemes >= SEUIL_VENTILO_MARCHE)
  {
    VENTILO_Marche(&ventilo);
  }
  else if (t_dixiemes <= SEUIL_VENTILO_ARRET)
  {
    VENTILO_Arret(&ventilo);
  }
}

/**
  * @brief  Mesure de température périodique (non bloquante), régulation du
  *         ventilateur et affichage sur l'UART.
  */
static void Suivi_Temperature(void)
{
  static uint32_t dernier_instant = 0;
  int16_t t;                      /* dixièmes de °C (248 = 24,8 °C) */

  if (HAL_GetTick() - dernier_instant < PERIODE_TEMP_MS)
  {
    return;
  }
  dernier_instant = HAL_GetTick();

  if (TMP235_LireTemperature(&capteur_temp, &t) == HAL_OK)
  {
    char msg[48];
    int a = abs(t);

    derniere_temperature = t;
    temperature_valide = 1U;
    if (ihm.mode[IHM_VENTILO] == IHM_MODE_AUTO)
    {
      Reguler_Ventilo(t);         /* en manuel, ce sont les boutons qui décident */
    }

    /* Le début de la ligne ne change pas : Node-RED la lit toujours pareil */
    int n = snprintf(msg, sizeof msg, "T = %s%d.%d C  ventilo %s%s\r\n",
                     (t < 0) ? "-" : "", a / 10, a % 10,
                     VENTILO_EstEnMarche(&ventilo) ? "ON" : "OFF",
                     (ihm.mode[IHM_VENTILO] == IHM_MODE_AUTO) ? "" : " (manuel)");
    HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)n, 100);
  }
}

/**
  * @brief  Lit les deux boutons toutes les 10 ms (non bloquant) et applique
  *         tout de suite un changement de mode.
  */
static void Gerer_Boutons(void)
{
  static uint32_t dernier_instant = 0;
  uint32_t maintenant = HAL_GetTick();
  IHM_Etat avant = ihm;

  if (maintenant - dernier_instant < PERIODE_BOUTONS_MS)
  {
    return;
  }
  dernier_instant = maintenant;

  if (BOUTON_Scruter(&bouton_selection, maintenant) == BOUTON_APPUI_COURT)
  {
    ihm = IHM_TraiterAppui(ihm, IHM_BOUTON_SELECTION);
  }
  if (BOUTON_Scruter(&bouton_action, maintenant) == BOUTON_APPUI_COURT)
  {
    ihm = IHM_TraiterAppui(ihm, IHM_BOUTON_ACTION);
  }
  if (ihm.mode[IHM_VENTILO] != avant.mode[IHM_VENTILO])
  {
    Appliquer_Mode_Ventilo();
  }
  if (ihm.mode[IHM_POMPE] != avant.mode[IHM_POMPE])
  {
    Appliquer_Mode_Pompe();
  }
  Surveiller_Pompe_Manuelle();
}

/**
  * @brief  Sécurité : la pompe forcée en marche s'arrête seule au bout de
  *         POMPE_MANUEL_DUREE_MAX_MS (oubli = réservoir vidé, pompe à sec).
  *         Elle passe en MANUEL ARRET : l'écran affiche "P:M OFF".
  */
static void Surveiller_Pompe_Manuelle(void)
{
  IHM_Etat nouvel_etat = ihm;

  if ((ihm.mode[IHM_POMPE] == IHM_MODE_MANUEL_MARCHE) &&
      ((HAL_GetTick() - debut_pompe_manuelle) >= POMPE_MANUEL_DUREE_MAX_MS))
  {
    nouvel_etat.mode[IHM_POMPE] = IHM_MODE_MANUEL_ARRET;
    ihm = nouvel_etat;
    Appliquer_Mode_Pompe();
  }
}

/**
  * @brief  Met le ventilateur dans l'état voulu par son mode.
  * @note   Retour en AUTO : décision immédiate avec la dernière température
  *         (marche si >= 27,0 °C, sinon arrêt), puis l'hystérésis reprend.
  */
static void Appliquer_Mode_Ventilo(void)
{
  switch (ihm.mode[IHM_VENTILO])
  {
    case IHM_MODE_MANUEL_MARCHE:
      VENTILO_Marche(&ventilo);
      break;
    case IHM_MODE_MANUEL_ARRET:
      VENTILO_Arret(&ventilo);
      break;
    default:                                      /* AUTO */
      if (temperature_valide && (derniere_temperature >= SEUIL_VENTILO_MARCHE))
      {
        VENTILO_Marche(&ventilo);
      }
      else
      {
        VENTILO_Arret(&ventilo);
      }
      break;
  }
}

/**
  * @brief  Met la pompe dans l'état voulu par son mode.
  * @note   En manuel, l'arrosage automatique est en pause (MANUEL MARCHE
  *         limité à 10 s). Retour en AUTO : l'automate repart de REPOS,
  *         pompe arrêtée (un DEFAUT est effacé).
  */
static void Appliquer_Mode_Pompe(void)
{
  switch (ihm.mode[IHM_POMPE])
  {
    case IHM_MODE_MANUEL_MARCHE:
      suivi_humidite_arrosage_auto(0U);
      pompe_marche();
      debut_pompe_manuelle = HAL_GetTick();   /* départ du chrono de sécurité */
      break;
    case IHM_MODE_MANUEL_ARRET:
      suivi_humidite_arrosage_auto(0U);
      pompe_arret();
      break;
    default:                                      /* AUTO */
      suivi_humidite_arrosage_auto(1U);
      break;
  }
}

/**
  * @brief  Toutes les 100 ms, recalcule les deux lignes du LCD et ne réécrit
  *         que celles qui ont changé (pas de clignotement, peu de temps perdu).
  */
static void Rafraichir_Lcd(void)
{
  static uint32_t dernier_instant = 0;
  static char affiche[LCD_NB_LIGNES][IHM_LONGUEUR_LIGNE + 1U];   /* à l'écran */
  char ligne[LCD_NB_LIGNES][IHM_LONGUEUR_LIGNE + 1U];
  IHM_Mesures m;

  if (HAL_GetTick() - dernier_instant < PERIODE_LCD_MS)
  {
    return;
  }
  dernier_instant = HAL_GetTick();

  m.temperature        = derniere_temperature;
  m.temperature_valide = temperature_valide;
  m.humidite           = suivi_humidite_dernier_pourcent();
  m.ventilo_en_marche  = VENTILO_EstEnMarche(&ventilo);
  m.pompe_en_marche    = pompe_est_en_marche();
  m.pompe_en_defaut    = (arrosage_etat() == ARROSAGE_DEFAUT) ? 1U : 0U;

  IHM_FormaterLigne1(&m, ligne[0]);
  IHM_FormaterLigne2(ihm, &m, ligne[1]);
  for (uint8_t i = 0U; i < LCD_NB_LIGNES; i++)
  {
    /* On ne retient la ligne comme affichée que si l'écriture a réussi :
       sinon elle sera réessayée au prochain rafraîchissement */
    if ((strcmp(ligne[i], affiche[i]) != 0) &&
        (LCD_EcrireLigne(&lcd, i, ligne[i]) == HAL_OK))
    {
      memcpy(affiche[i], ligne[i], sizeof ligne[i]);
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
