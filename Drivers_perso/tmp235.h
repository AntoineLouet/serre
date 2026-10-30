/**
  ******************************************************************************
  * @file    tmp235.h
  * @brief   Pilote du capteur de temperature analogique TI TMP235.
  *
  * Le TMP235 delivre une tension proportionnelle a la temperature :
  * 500 mV a 0 degC et 10 mV/degC (datasheet TI SBOS857E).
  * La formule lineaire utilisee est valable de -40 degC a +100 degC.
  *
  * Cablage (Nucleo-G031K8) :
  *   VDD  -> +3V3 (CN4 broche 14), condensateur 100 nF entre VDD et GND
  *   GND  -> GND  (CN4 broche 2)
  *   VOUT -> A1 = PA1 = ADC_CHANNEL_1 (CN4 broche 11)
  *
  * La temperature est renvoyee en dixiemes de degre (253 = 25,3 degC) pour
  * eviter les calculs.
  *
  ******************************************************************************
  */

#ifndef TMP235_H
#define TMP235_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define TMP235_OFFSET_MV        500   /* tension de sortie a 0 degC */
#define TMP235_PENTE_MV_PAR_C   10    /* gain du capteur */
#define TMP235_NB_ECHANTILLONS  8U    /* conversions moyennees par lecture */

typedef struct
{
  ADC_HandleTypeDef *hadc;   /* ADC sur lequel VOUT est branche */
  uint32_t canal;            /* canal ADC, ex. ADC_CHANNEL_1 */
  uint32_t vref_mv;          /* tension de reference de l'ADC en mV */
} TMP235_HandleTypeDef;


  // @brief  Associe le capteur a son ADC et a son canal.
  // @note   L'ADC doit avoir ete initialise avec ADC_Serre_Init().

void TMP235_Init(TMP235_HandleTypeDef *capteur, ADC_HandleTypeDef *hadc, uint32_t canal, uint32_t vref_mv);


  // @brief  Mesure la tension de sortie du capteur (moyenne de plusieurs lectures).
  // @retval statut HAL de la mesure
  
HAL_StatusTypeDef TMP235_LireMillivolts(const TMP235_HandleTypeDef *capteur, uint32_t *mv);


  // @brief  Mesure la temperature.
  // @retval statut HAL de la mesure
  
HAL_StatusTypeDef TMP235_LireTemperature(const TMP235_HandleTypeDef *capteur, int16_t *t_dixiemes);


  // @brief  Convertit la tension du capteur en temperature.
  // @retval temperature en dixiemes de degC
  
int16_t TMP235_MillivoltsVersDixiemes(uint32_t mv);

#ifdef __cplusplus
}
#endif

#endif /* TMP235_H */
