/**
  ******************************************************************************
  * @file    tmp235.c
  * @brief   Pilote du capteur de temperature analogique TI TMP235.
  ******************************************************************************
  */

#include "tmp235.h"
#include "adc_serre.h"

void TMP235_Init(TMP235_HandleTypeDef *capteur, ADC_HandleTypeDef *hadc, uint32_t canal, uint32_t vref_mv)
{
  if (capteur == NULL)
  {
    return;
  }

  capteur->hadc = hadc;
  capteur->canal = canal;
  capteur->vref_mv = vref_mv;
}

HAL_StatusTypeDef TMP235_LireMillivolts(const TMP235_HandleTypeDef *capteur, uint32_t *mv)
{
  uint16_t brut = 0U;
  HAL_StatusTypeDef statut;

  if ((capteur == NULL) || (mv == NULL))
  {
    return HAL_ERROR;
  }

  statut = ADC_Serre_LireMoyenne(capteur->hadc, capteur->canal, TMP235_NB_ECHANTILLONS, &brut);
  if (statut == HAL_OK)
  {
    *mv = ADC_Serre_VersMillivolts(brut, capteur->vref_mv);
  }
  return statut;
}

HAL_StatusTypeDef TMP235_LireTemperature(const TMP235_HandleTypeDef *capteur, int16_t *t_dixiemes)
{
  uint32_t mv = 0U;
  HAL_StatusTypeDef statut;

  if (t_dixiemes == NULL)
  {
    return HAL_ERROR;
  }

  statut = TMP235_LireMillivolts(capteur, &mv);
  if (statut == HAL_OK)
  {
    *t_dixiemes = TMP235_MillivoltsVersDixiemes(mv);
  }
  return statut;
}

int16_t TMP235_MillivoltsVersDixiemes(uint32_t mv)
{
  /* T (degC) = (VOUT - 500 mV) / 10 mV, multiplie par 10 pour les dixiemes */
  return (int16_t)((((int32_t)mv - TMP235_OFFSET_MV) * 10) / TMP235_PENTE_MV_PAR_C);
}
