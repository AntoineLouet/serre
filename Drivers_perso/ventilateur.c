/**
  ******************************************************************************
  * @file    ventilateur.c
  * @brief   Pilote du ventilateur de la serre, commande par la MotoDriver2.
  ******************************************************************************
  */

#include "ventilateur.h"

void VENTILO_Init(VENTILO_HandleTypeDef *ventilo,
                  GPIO_TypeDef *port_in1, uint16_t pin_in1,
                  GPIO_TypeDef *port_in2, uint16_t pin_in2)
{
  if (ventilo == NULL)
  {
    return;
  }

  ventilo->port_in1 = port_in1;
  ventilo->pin_in1 = pin_in1;
  ventilo->port_in2 = port_in2;
  ventilo->pin_in2 = pin_in2;

  /* Etat connu au demarrage : ventilateur arrete */
  VENTILO_Arret(ventilo);
}

void VENTILO_Marche(VENTILO_HandleTypeDef *ventilo)
{
  if (ventilo == NULL)
  {
    return;
  }

  /* Input 2 d'abord a 0 pour ne jamais alimenter le ventilateur a l'envers */
  HAL_GPIO_WritePin(ventilo->port_in2, ventilo->pin_in2, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(ventilo->port_in1, ventilo->pin_in1, GPIO_PIN_SET);
  ventilo->en_marche = 1U;
}

void VENTILO_Arret(VENTILO_HandleTypeDef *ventilo)
{
  if (ventilo == NULL)
  {
    return;
  }

  HAL_GPIO_WritePin(ventilo->port_in1, ventilo->pin_in1, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(ventilo->port_in2, ventilo->pin_in2, GPIO_PIN_RESET);
  ventilo->en_marche = 0U;
}

uint8_t VENTILO_EstEnMarche(const VENTILO_HandleTypeDef *ventilo)
{
  if (ventilo == NULL)
  {
    return 0U;
  }

  return ventilo->en_marche;
}
