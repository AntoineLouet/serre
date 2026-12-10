/* Remplace main.h / la HAL STM32 pour compiler les tests sur PC. */
#ifndef MAIN_H_SIMULE
#define MAIN_H_SIMULE

#include <stdint.h>
#include <stddef.h>

typedef struct { uint32_t id; } GPIO_TypeDef;

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef enum { HAL_OK = 0, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;

extern uint32_t SystemCoreClock;

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState etat);
void HAL_Delay(uint32_t ms);

#endif /* MAIN_H_SIMULE */
