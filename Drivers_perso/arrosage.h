/**
 * @file    arrosage.h
 * @brief   Régulation automatique de l'humidité du sol par impulsions d'arrosage.
 */
#ifndef ARROSAGE_H
#define ARROSAGE_H

#include <stdint.h>

/* ---- Mode ---------------------------------------------------------------- */
/* 0 = FONCTIONNEMENT NORMAL : on arrose quand le sol est SEC (humidité < seuil bas).
 * 1 = MODE BANC DE TEST     : logique INVERSE, la pompe se déclenche quand le capteur
 *     est dans l'EAU (humidité >= seuil haut). Pratique pour tester la pompe à
 *     l'établi, mais à REMETTRE À 0 avant la démonstration. */
#define ARROSAGE_MODE_BANC          1U

/* ---- Réglages ------------------------------------------------------------ */
#define ARROSAGE_SEUIL_BAS          30U      /* % : en dessous, on arrose          */
#define ARROSAGE_SEUIL_HAUT         50U      /* % : au-dessus, on arrête           */
#define ARROSAGE_DUREE_POMPE_MS     3000U    /* durée d'une impulsion d'arrosage   */
#define ARROSAGE_DUREE_DIFFUSION_MS 30000U   /* attente diffusion de l'eau         */
#define ARROSAGE_NB_IMPULSIONS_MAX  5U       /* au-delà : défaut (réservoir vide ?) */

typedef enum
{
    ARROSAGE_REPOS,       /* humidité suffisante, pompe à l'arrêt      */
    ARROSAGE_POMPE,       /* impulsion d'arrosage en cours             */
    ARROSAGE_DIFFUSION,   /* pompe arrêtée, l'eau se diffuse           */
    ARROSAGE_DEFAUT       /* trop d'impulsions sans effet : arrêt      */
} arrosage_etat_t;

void            arrosage_init(void);
void            arrosage_tache(uint8_t humidite_pct);   /* appel à chaque tour de boucle */
arrosage_etat_t arrosage_etat(void);
const char     *arrosage_etat_texte(void);              /* pour l'affichage */

#endif /* ARROSAGE_H */
