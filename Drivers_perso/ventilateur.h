/**
  ******************************************************************************
  * @file    ventilateur.h
  * @brief   Pilote du ventilateur de la serre, commande par la MotoDriver2.
  *
  * Le ventilateur (Sunon MF50100V1, 5 V, 155 mA) est branche sur la voie
  * "DC Motor 1" de la MotoDriver2 (circuit L298N). Le cavalier
  * "DC Motor 1 Jumper" doit rester en place : la voie est alors commandee
  * uniquement par Input 1 et Input 2.
  *
  *   Input 1 = 1, Input 2 = 0 : ventilateur en marche
  *   Input 1 = 0, Input 2 = 0 : ventilateur arrete
  *
  * Un ventilateur 2 fils ne doit jamais etre alimente a l'envers :
  * ce pilote laisse toujours Input 2 a 0.
  *
  * Cablage (Nucleo-G031K8) :
  *   Input 1 -> D9 = PA8 (label CubeMX VENTILO_IN1)
  *   Input 2 -> D8 = PB8 (label CubeMX VENTILO_IN2)
  *   GND de la MotoDriver2 -> GND de la Nucleo (masse commune obligatoire)
  *
  ******************************************************************************
  */

#ifndef VENTILATEUR_H
#define VENTILATEUR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct
{
  GPIO_TypeDef *port_in1;   /* port relie a Input 1 */
  uint16_t pin_in1;         /* broche reliee a Input 1 */
  GPIO_TypeDef *port_in2;   /* port relie a Input 2 */
  uint16_t pin_in2;         /* broche reliee a Input 2 */
  uint8_t en_marche;        /* 1 si le ventilateur tourne, 0 sinon */
} VENTILO_HandleTypeDef;


  // @brief  Associe le ventilateur a ses deux broches et l'arrete.
  // @note   Les broches doivent deja etre en sortie (MX_GPIO_Init).

void VENTILO_Init(VENTILO_HandleTypeDef *ventilo,
                  GPIO_TypeDef *port_in1, uint16_t pin_in1,
                  GPIO_TypeDef *port_in2, uint16_t pin_in2);


  // @brief  Met le ventilateur en marche.

void VENTILO_Marche(VENTILO_HandleTypeDef *ventilo);


  // @brief  Arrete le ventilateur.

void VENTILO_Arret(VENTILO_HandleTypeDef *ventilo);


  // @brief  Indique si le ventilateur tourne.
  // @retval 1 en marche, 0 arrete

uint8_t VENTILO_EstEnMarche(const VENTILO_HandleTypeDef *ventilo);

#ifdef __cplusplus
}
#endif

#endif /* VENTILATEUR_H */
