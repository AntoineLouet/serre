/**
  ******************************************************************************
  * @file    adc_serre.c
  * @brief   Lecture des entrees analogiques de la serre sur un ADC partage.
  ******************************************************************************
  */

#include "adc_serre.h"

/* Duree maximale d'une conversion */
#define ADC_SERRE_TIMEOUT_MS   10U

HAL_StatusTypeDef ADC_Serre_Init(ADC_HandleTypeDef *hadc)
{
  if (hadc == NULL)
  {
    return HAL_ERROR;
  }

  /* En mode "not fully configurable", les canaux s'ajoutent au lieu de se
     remplacer : la lecture canal par canal ne fonctionnerait pas. */
  if ((hadc->Init.ScanConvMode == ADC_SCAN_SEQ_FIXED) ||
      (hadc->Init.ScanConvMode == ADC_SCAN_SEQ_FIXED_BACKWARD))
  {
    return HAL_ERROR;
  }

  return HAL_ADCEx_Calibration_Start(hadc);
}

HAL_StatusTypeDef ADC_Serre_LireCanal(ADC_HandleTypeDef *hadc, uint32_t canal, uint16_t *valeur)
{
  ADC_ChannelConfTypeDef conf = {0};
  HAL_StatusTypeDef statut;

  if ((hadc == NULL) || (valeur == NULL))
  {
    return HAL_ERROR;
  }

  /* Le canal demande remplace le precedent au rang 1 */
  conf.Channel = canal;
  conf.Rank = ADC_REGULAR_RANK_1;
  conf.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  statut = HAL_ADC_ConfigChannel(hadc, &conf);
  if (statut != HAL_OK)
  {
    return statut;
  }

  statut = HAL_ADC_Start(hadc);
  if (statut != HAL_OK)
  {
    return statut;
  }

  statut = HAL_ADC_PollForConversion(hadc, ADC_SERRE_TIMEOUT_MS);
  if (statut == HAL_OK)
  {
    *valeur = (uint16_t)HAL_ADC_GetValue(hadc);
  }

  (void)HAL_ADC_Stop(hadc);
  return statut;
}

HAL_StatusTypeDef ADC_Serre_LireMoyenne(ADC_HandleTypeDef *hadc, uint32_t canal, uint8_t nb, uint16_t *valeur)
{
  uint32_t somme = 0U;
  uint16_t mesure = 0U;
  HAL_StatusTypeDef statut;

  if ((nb == 0U) || (valeur == NULL))
  {
    return HAL_ERROR;
  }

  for (uint8_t i = 0U; i < nb; i++)
  {
    statut = ADC_Serre_LireCanal(hadc, canal, &mesure);
    if (statut != HAL_OK)
    {
      return statut;
    }
    somme += mesure;
  }

  /* Moyenne arrondie a l'entier le plus proche */
  *valeur = (uint16_t)((somme + (nb / 2U)) / nb);
  return HAL_OK;
}

uint32_t ADC_Serre_VersMillivolts(uint16_t brut, uint32_t vref_mv)
{
  return ((uint32_t)brut * vref_mv) / ADC_SERRE_VALEUR_MAX;
}
