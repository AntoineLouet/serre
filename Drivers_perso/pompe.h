/**
 * @file    pompe.h
 * @brief   Driver de la pompe d'arrosage, commandée via la MotoDriver2 (L298N).
 *
 * La pompe est sur la voie 2 de la MotoDriver2 :
 *   OUT3 -> fil + (VCC) de la pompe,  OUT4 -> fil - (GND) de la pompe.
 *   Le jumper "DC Motor 2" doit rester en place (voie validée en permanence,
 *   commandée uniquement par IN3 et IN4).
 *
 *   IN3 = 1, IN4 = 0 : pompe en marche
 *   IN3 = 0, IN4 = 0 : pompe à l'arrêt
 *   IN4 reste toujours à 0 : la pompe ne tourne jamais à l'envers.
 *
 * Câblage (Nucleo-G031K8) :
 *   IN3 -> A2 = PA4 (label CubeMX POMPE_IN3)
 *   IN4 -> A3 = PA5 (label CubeMX POMPE_IN4)
 *   GND de la MotoDriver2 -> GND de la Nucleo (masse commune obligatoire)
 *
 * Broches libres côté ventilateur (voie 1 : D9 = PA8, D8 = PB8) : pas de conflit.
 */
#ifndef POMPE_H
#define POMPE_H

#include <stdint.h>

void    pompe_init(void);              /* met la pompe à l'arrêt         */
void    pompe_marche(void);            /* IN3 = 1, IN4 = 0 : en marche   */
void    pompe_arret(void);             /* IN3 = 0, IN4 = 0 : à l'arrêt   */
uint8_t pompe_est_en_marche(void);     /* 1 si en marche, 0 sinon        */

#endif /* POMPE_H */
