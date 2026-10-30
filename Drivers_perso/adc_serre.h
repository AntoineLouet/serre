/**
  ******************************************************************************
  * @file    adc_serre.h
  * @brief   Lecture des entrees analogiques de la serre sur un ADC partage.
  *
  * Plusieurs capteurs (temperature, humidite du sol, ...) sont branches sur
  * le meme ADC. Avant chaque conversion, ce module place le canal demande au
  * rang 1 du sequenceur : un seul canal est donc converti a la fois.
  *
  * Configuration CubeMX attendue pour l'ADC1 :
  *   - Sequencer               : "Sequencer set to fully configurable"
  *   - Number Of Conversion    : 1
  *   - Sampling Time Common 1  : 79.5 cycles 
  *   - chaque broche utilisee activee (ex. IN0 = PA0 = A0, IN1 = PA1 = A1)
  ******************************************************************************
  */

#ifndef ADC_SERRE_H
#define ADC_SERRE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define ADC_SERRE_VALEUR_MAX   4095U


  // @brief  Verifie la configuration de l'ADC et lance sa calibration.
  // @retval HAL_OK, ou HAL_ERROR si le sequenceur n'est pas "fully configurable"
  
HAL_StatusTypeDef ADC_Serre_Init(ADC_HandleTypeDef *hadc);

  // @brief  Effectue une conversion unique sur un canal.
  // @retval statut HAL de la conversion
  
HAL_StatusTypeDef ADC_Serre_LireCanal(ADC_HandleTypeDef *hadc, uint32_t canal, uint16_t *valeur);

  // @brief  Lit plusieurs fois un canal et renvoie la moyenne (reduit le bruit).
  // @retval statut HAL de la premiere conversion en echec, sinon HAL_OK
  
HAL_StatusTypeDef ADC_Serre_LireMoyenne(ADC_HandleTypeDef *hadc, uint32_t canal, uint8_t nb, uint16_t *valeur);

  // @brief  Convertit une valeur brute en millivolts.
  // @retval tension en mV

uint32_t ADC_Serre_VersMillivolts(uint16_t brut, uint32_t vref_mv);

#ifdef __cplusplus
}
#endif

#endif /* ADC_SERRE_H */
