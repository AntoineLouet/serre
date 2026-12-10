/**
 * @file    suivi_humidite.c
 * @brief   Surveillance périodique de l'humidité, arrosage automatique
 *          et affichage UART.
 */
#include "suivi_humidite.h"
#include "capteur_humidite.h"
#include "arrosage.h"
#include "pompe.h"
#include <stdio.h>

static UART_HandleTypeDef *s_huart           = NULL;
static uint32_t            s_dernier_instant = 0;                        /* ms */
static uint8_t             s_dernier_pct     = CAPTEUR_HUMIDITE_ERREUR;
static uint8_t             s_arrosage_auto   = 1U;    /* 0 = pompe en manuel */

/* Texte de fin de ligne : état de l'automate, ou mode manuel */
static const char *texte_arrosage(void)
{
    if (s_arrosage_auto)
    {
        return arrosage_etat_texte();
    }
    return pompe_est_en_marche() ? "MANUEL ON" : "MANUEL OFF";
}

/* Envoie une ligne formatée sur l'UART */
static void afficher(uint16_t brut, uint8_t pct)
{
    char          msg[96];
    int           n;
    unsigned long t = (unsigned long)(HAL_GetTick() / 1000U);   /* temps en s */

    if (pct == CAPTEUR_HUMIDITE_ERREUR)
    {
        n = snprintf(msg, sizeof msg,
                     "[%5lu s] Humidite : DEFAUT CAPTEUR (ADC = %4u)  %s" SUIVI_HUMIDITE_FIN_LIGNE,
                     t, (unsigned)brut, texte_arrosage());
    }
    else
    {
        n = snprintf(msg, sizeof msg,
                     "[%5lu s] Humidite : %3u %%  (ADC = %4u)  %s" SUIVI_HUMIDITE_FIN_LIGNE,
                     t, (unsigned)pct, (unsigned)brut, texte_arrosage());
    }

    if (n <= 0)
    {
        return;                                  /* erreur de formatage */
    }
    if (n >= (int)sizeof msg)
    {
        n = (int)sizeof msg - 1;                 /* message tronqué */
    }
    HAL_UART_Transmit(s_huart, (uint8_t *)msg, (uint16_t)n, 100);
}

void suivi_humidite_init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart)
{
    s_huart = huart;
    capteur_humidite_init(hadc);
    arrosage_init();                             /* pompe à l'arrêt au démarrage */
    s_dernier_instant = HAL_GetTick();
}

void suivi_humidite_tache(void)
{
    if (s_huart == NULL)
    {
        return;                                  /* module non initialisé */
    }

    /* L'automate d'arrosage tourne à chaque tour de boucle (gestion des durées),
       avec la dernière humidité mesurée. En manuel, il est en pause. */
    if (s_arrosage_auto)
    {
        arrosage_tache(s_dernier_pct);
    }

    /* Non bloquant : mesure + affichage seulement si la période est écoulée */
    if (HAL_GetTick() - s_dernier_instant < SUIVI_HUMIDITE_PERIODE_MS)
    {
        return;
    }
    s_dernier_instant = HAL_GetTick();

    uint16_t brut = capteur_humidite_lire_brut();
    s_dernier_pct = capteur_humidite_brut_vers_pourcent(brut);
    afficher(brut, s_dernier_pct);
}

uint8_t suivi_humidite_dernier_pourcent(void)
{
    return s_dernier_pct;
}

void suivi_humidite_arrosage_auto(uint8_t actif)
{
    actif = (actif != 0U) ? 1U : 0U;
    if (actif && !s_arrosage_auto)
    {
        arrosage_init();      /* repart de REPOS, pompe arrêtée, DEFAUT effacé */
    }
    s_arrosage_auto = actif;
}
