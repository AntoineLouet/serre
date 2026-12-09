/**
 * @file    capteur_humidite.h
 * @brief   Driver du capteur d'humidité du sol
 *          Grove Capacitive Soil Moisture Sensor (Seeed 101020614).
 *
 * Câblage : VCC -> 3V3, GND -> GND, SIG -> PA0 (A0, ADC1_IN0).
 * Principe : le capteur fournit une tension qui diminue quand
 *            l'humidité augmente. L'ADC 12 bits la convertit en 0..4095,
 *            puis le driver la convertit en pourcentage (0 % = air, 100 % = eau).
 */
#ifndef CAPTEUR_HUMIDITE_H
#define CAPTEUR_HUMIDITE_H

#include "stm32g0xx_hal.h"
#include <stdint.h>

/* ---- Étalonnage (mesures du 30/10/2026) ---------------------------------- */
#define CAPTEUR_HUMIDITE_SEC          2600U  /* valeur ADC capteur à l'air libre  */
#define CAPTEUR_HUMIDITE_EAU          1620U  /* valeur ADC capteur dans l'eau     */

/* ---- Réglages ------------------------------------------------------------ */
#define CAPTEUR_HUMIDITE_CANAL        ADC_CHANNEL_0  /* A0 = PA0 (l'ADC est partagé) */
#define CAPTEUR_HUMIDITE_NB_MESURES   8U     /* mesures moyennées par lecture     */
#define CAPTEUR_HUMIDITE_MARGE        300U   /* tolérance hors étalonnage         */
#define CAPTEUR_HUMIDITE_TIMEOUT_MS   10U    /* attente max d'une conversion ADC  */

/* Valeur renvoyée par les fonctions "pourcent" en cas de mesure impossible */
#define CAPTEUR_HUMIDITE_ERREUR       0xFFU

/**
 * @brief  Initialise le driver et étalonne l'ADC.
 * @param  hadc  ADC configuré par CubeMX (ex. &hadc1)
 */
void capteur_humidite_init(ADC_HandleTypeDef *hadc);

/**
 * @brief  Lit la valeur brute moyennée du capteur.
 * @retval 0..4095, ou 0 si une conversion ADC a échoué
 */
uint16_t capteur_humidite_lire_brut(void);

/**
 * @brief  Convertit une valeur brute en pourcentage d'humidité.
 * @param  brut  valeur ADC (0..4095)
 * @retval 0..100 %, ou CAPTEUR_HUMIDITE_ERREUR si la valeur est hors plage
 */
uint8_t capteur_humidite_brut_vers_pourcent(uint16_t brut);

/**
 * @brief  Lit l'humidité du sol en pourcentage.
 * @retval 0..100 %, ou CAPTEUR_HUMIDITE_ERREUR si capteur en défaut
 */
uint8_t capteur_humidite_lire_pourcent(void);

#endif /* CAPTEUR_HUMIDITE_H */
