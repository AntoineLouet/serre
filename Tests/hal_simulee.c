/* HAL simulee : memorise les ecritures sur les broches pour les tests. */
#include "hal_simulee.h"

uint32_t SystemCoreClock = 16000000U;

HalSimulee hal = {0};

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
  (void)port;
  (void)pin;
  return hal.niveau_lu;
}

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState etat)
{
  if (hal.nb_ecritures < HAL_SIM_MAX_ECRITURES)
  {
    hal.ecritures[hal.nb_ecritures].port = port;
    hal.ecritures[hal.nb_ecritures].pin = pin;
    hal.ecritures[hal.nb_ecritures].niveau = (uint8_t)etat;
    hal.nb_ecritures++;
  }
}

void HAL_Delay(uint32_t ms)
{
  hal.total_delai_ms += ms;
}

void hal_simulee_raz(void)
{
  memset(&hal, 0, sizeof hal);
  hal.niveau_lu = GPIO_PIN_SET;     /* bouton relache (pull-up) */
}
