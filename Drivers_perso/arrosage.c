/**
 * @file    arrosage.c
 * @brief   Automate de régulation de l'humidité (non bloquant).
 */
#include "arrosage.h"
#include "pompe.h"
#include "capteur_humidite.h"     /* CAPTEUR_HUMIDITE_ERREUR */
#include "stm32g0xx_hal.h"        /* HAL_GetTick */

static arrosage_etat_t s_etat        = ARROSAGE_REPOS;
static uint32_t        s_debut_etat  = 0;     /* instant d'entrée dans l'état (ms) */
static uint8_t         s_nb_impulsions = 0;

/* Faut-il arroser ? (normal : sol sec ; mode banc : capteur dans l'eau) */
static uint8_t doit_arroser(uint8_t humidite_pct)
{
#if ARROSAGE_MODE_BANC
    return (humidite_pct >= ARROSAGE_SEUIL_HAUT);
#else
    return (humidite_pct < ARROSAGE_SEUIL_BAS);
#endif
}

/* L'objectif est-il atteint ? (normal : assez humide ; mode banc : retiré de l'eau) */
static uint8_t objectif_atteint(uint8_t humidite_pct)
{
#if ARROSAGE_MODE_BANC
    return (humidite_pct < ARROSAGE_SEUIL_BAS);
#else
    return (humidite_pct >= ARROSAGE_SEUIL_HAUT);
#endif
}

/* Change d'état et mémorise l'instant du changement */
static void passer_a(arrosage_etat_t nouvel_etat)
{
    s_etat       = nouvel_etat;
    s_debut_etat = HAL_GetTick();
}

void arrosage_init(void)
{
    pompe_init();
    s_nb_impulsions = 0;
    passer_a(ARROSAGE_REPOS);
}

void arrosage_tache(uint8_t humidite_pct)
{
    uint32_t ecoule = HAL_GetTick() - s_debut_etat;

    /* Sécurité : pas de mesure fiable -> pompe coupée */
    if ((humidite_pct == CAPTEUR_HUMIDITE_ERREUR) && (s_etat != ARROSAGE_DEFAUT))
    {
        pompe_arret();
        passer_a(ARROSAGE_REPOS);
        return;
    }

    switch (s_etat)
    {
    case ARROSAGE_REPOS:
        if (doit_arroser(humidite_pct))
        {
            s_nb_impulsions = 0;
            pompe_marche();
            passer_a(ARROSAGE_POMPE);
        }
        break;

    case ARROSAGE_POMPE:
        if (ecoule >= ARROSAGE_DUREE_POMPE_MS)
        {
            pompe_arret();
            s_nb_impulsions++;
            passer_a(ARROSAGE_DIFFUSION);
        }
        break;

    case ARROSAGE_DIFFUSION:
        if (ecoule >= ARROSAGE_DUREE_DIFFUSION_MS)
        {
            if (objectif_atteint(humidite_pct))
            {
                passer_a(ARROSAGE_REPOS);                 /* objectif atteint      */
            }
            else if (s_nb_impulsions >= ARROSAGE_NB_IMPULSIONS_MAX)
            {
                passer_a(ARROSAGE_DEFAUT);                /* arrosage sans effet   */
            }
            else
            {
                pompe_marche();                           /* nouvelle impulsion    */
                passer_a(ARROSAGE_POMPE);
            }
        }
        break;

    case ARROSAGE_DEFAUT:
    default:
        pompe_arret();                                    /* attend un RESET       */
        break;
    }
}

arrosage_etat_t arrosage_etat(void)
{
    return s_etat;
}

const char *arrosage_etat_texte(void)
{
    switch (s_etat)
    {
    case ARROSAGE_REPOS:     return "REPOS";
    case ARROSAGE_POMPE:     return "POMPE ON";
    case ARROSAGE_DIFFUSION: return "DIFFUSION";
    case ARROSAGE_DEFAUT:    return "DEFAUT ARROSAGE";
    default:                 return "?";
    }
}
