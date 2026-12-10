/**
 * @file    suivi_humidite.h
 * @brief   Surveillance périodique de l'humidité du sol et affichage
 *          sur la liaison série (UART).
 *
 * Utilisation dans main.c :
 *   - une fois au démarrage : suivi_humidite_init(&hadc1, &huart2);
 *   - à chaque tour de while(1) : suivi_humidite_tache();
 */
#ifndef SUIVI_HUMIDITE_H
#define SUIVI_HUMIDITE_H

#include "stm32g0xx_hal.h"
#include <stdint.h>

/* ---- Réglages (modifiables sans toucher à main.c) ----------------------- */
#define SUIVI_HUMIDITE_PERIODE_MS   2000U    /* intervalle entre deux mesures  */
#define SUIVI_HUMIDITE_FIN_LIGNE    "\r\n"   /* mettre "\n" si lignes vides    */

/**
 * @brief  Initialise le capteur et la liaison d'affichage.
 * @param  hadc   ADC du capteur (ex. &hadc1)
 * @param  huart  UART d'affichage (ex. &huart2)
 */
void suivi_humidite_init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart);

/**
 * @brief  À appeler à chaque tour de boucle. Non bloquant : ne fait
 *         une mesure et un affichage que si la période est écoulée.
 */
void suivi_humidite_tache(void);

/**
 * @brief  Dernière humidité mesurée, pour les autres modules (ex. la pompe).
 * @retval 0..100 %, ou CAPTEUR_HUMIDITE_ERREUR (0xFF) si défaut ou pas encore mesuré
 */
uint8_t suivi_humidite_dernier_pourcent(void);

/**
 * @brief  Active (1) ou suspend (0) l'arrosage automatique.
 *         Suspendu : la pompe est pilotée à la main (pompe_marche / pompe_arret),
 *         les mesures et l'affichage UART continuent.
 *         Réactivé : l'automate repart de REPOS, pompe arrêtée (ce qui efface
 *         aussi un DEFAUT ARROSAGE sans RESET de la carte).
 */
void suivi_humidite_arrosage_auto(uint8_t actif);

#endif /* SUIVI_HUMIDITE_H */
