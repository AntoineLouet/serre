/**
 * @file    capteur_humidite.c
 * @brief   Implémentation du driver du capteur d'humidité du sol.
 */
#include "capteur_humidite.h"

/* ADC utilisé, mémorisé à l'initialisation (visible uniquement dans ce fichier) */
static ADC_HandleTypeDef *s_hadc = NULL;

/* ------------------------------------------------------------------------- */
/* Fonctions privées                                                         */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Réalise une seule conversion ADC.
 * @param  valeur  résultat de la conversion (0..4095)
 * @retval HAL_OK si la conversion a réussi
 */
static HAL_StatusTypeDef lire_une_mesure(uint16_t *valeur)
{
    HAL_StatusTypeDef statut;
    ADC_ChannelConfTypeDef conf = {0};

    /* L'ADC est partagé avec d'autres capteurs (ex. TMP235 sur A1) :
       on sélectionne notre canal avant chaque conversion. */
    conf.Channel      = CAPTEUR_HUMIDITE_CANAL;
    conf.Rank         = ADC_REGULAR_RANK_1;
    conf.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
    statut = HAL_ADC_ConfigChannel(s_hadc, &conf);
    if (statut != HAL_OK)
    {
        return statut;
    }

    HAL_ADC_Start(s_hadc);
    statut = HAL_ADC_PollForConversion(s_hadc, CAPTEUR_HUMIDITE_TIMEOUT_MS);
    if (statut == HAL_OK)
    {
        *valeur = (uint16_t)HAL_ADC_GetValue(s_hadc);
    }
    HAL_ADC_Stop(s_hadc);

    return statut;
}

/* ------------------------------------------------------------------------- */
/* Fonctions publiques                                                       */
/* ------------------------------------------------------------------------- */

void capteur_humidite_init(ADC_HandleTypeDef *hadc)
{
    s_hadc = hadc;
    HAL_ADCEx_Calibration_Start(s_hadc);   /* étalonnage interne du STM32G0 */
}

uint16_t capteur_humidite_lire_brut(void)
{
    uint32_t somme = 0;
    uint16_t mesure;

    if (s_hadc == NULL)
    {
        return 0;                           /* driver non initialisé */
    }

    /* Moyenne de plusieurs mesures pour réduire le bruit */
    for (uint8_t i = 0; i < CAPTEUR_HUMIDITE_NB_MESURES; i++)
    {
        if (lire_une_mesure(&mesure) != HAL_OK)
        {
            return 0;                       /* ADC en défaut */
        }
        somme += mesure;
    }

    return (uint16_t)(somme / CAPTEUR_HUMIDITE_NB_MESURES);
}

uint8_t capteur_humidite_brut_vers_pourcent(uint16_t brut)
{
    /* Valeur physiquement impossible : capteur débranché ou ADC en défaut */
    if ((brut > CAPTEUR_HUMIDITE_SEC + CAPTEUR_HUMIDITE_MARGE) ||
        (brut < CAPTEUR_HUMIDITE_EAU - CAPTEUR_HUMIDITE_MARGE))
    {
        return CAPTEUR_HUMIDITE_ERREUR;
    }

    /* Légèrement hors étalonnage : on borne à 0 % ou 100 % */
    if (brut >= CAPTEUR_HUMIDITE_SEC) return 0;
    if (brut <= CAPTEUR_HUMIDITE_EAU) return 100;

    /* Règle de trois : la tension baisse quand l'humidité augmente */
    return (uint8_t)(((uint32_t)(CAPTEUR_HUMIDITE_SEC - brut) * 100U)
                     / (CAPTEUR_HUMIDITE_SEC - CAPTEUR_HUMIDITE_EAU));
}

uint8_t capteur_humidite_lire_pourcent(void)
{
    return capteur_humidite_brut_vers_pourcent(capteur_humidite_lire_brut());
}
