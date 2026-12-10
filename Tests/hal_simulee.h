#ifndef HAL_SIMULEE_H
#define HAL_SIMULEE_H

#include "main.h"
#include <string.h>

#define HAL_SIM_MAX_ECRITURES  4000U

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
  uint8_t niveau;
} EcritureBroche;

typedef struct
{
  EcritureBroche ecritures[HAL_SIM_MAX_ECRITURES];
  uint32_t nb_ecritures;
  uint32_t total_delai_ms;
  GPIO_PinState niveau_lu;          /* valeur renvoyee par HAL_GPIO_ReadPin */
} HalSimulee;

extern HalSimulee hal;

void hal_simulee_raz(void);

#endif /* HAL_SIMULEE_H */
