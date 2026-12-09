/**
 * @file    pompe.c
 * @brief   Implémentation du driver de la pompe.
 */
#include "pompe.h"
#include "main.h"      /* POMPE_IN3_* / POMPE_IN4_* générés par CubeMX */

static uint8_t s_en_marche = 0;

void pompe_init(void)
{
    pompe_arret();
}

void pompe_marche(void)
{
    /* IN4 d'abord à 0 : jamais les deux broches à 1 en même temps */
    HAL_GPIO_WritePin(POMPE_IN4_GPIO_Port, POMPE_IN4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(POMPE_IN3_GPIO_Port, POMPE_IN3_Pin, GPIO_PIN_SET);
    s_en_marche = 1;
}

void pompe_arret(void)
{
    HAL_GPIO_WritePin(POMPE_IN3_GPIO_Port, POMPE_IN3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(POMPE_IN4_GPIO_Port, POMPE_IN4_Pin, GPIO_PIN_RESET);
    s_en_marche = 0;
}

uint8_t pompe_est_en_marche(void)
{
    return s_en_marche;
}
