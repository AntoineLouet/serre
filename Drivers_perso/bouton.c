/**
  ******************************************************************************
  * @file    bouton.c
  * @brief   Lecture d'un bouton poussoir avec anti-rebond (voir bouton.h).
  ******************************************************************************
  */

#include "bouton.h"

void BOUTON_Init(BOUTON_HandleTypeDef *bouton, GPIO_TypeDef *port, uint16_t pin)
{
  if (bouton == NULL)
  {
    return;
  }
  /* Au demarrage on fait comme si le bouton etait deja appuye et son appui
     long deja signale : il faut voir un relachement avant de compter un
     appui. Un bouton tenu pendant le reset ne declenche donc rien. */
  bouton->port = port;
  bouton->pin = pin;
  bouton->niveau_brut = 1U;
  bouton->instant_brut = 0U;
  bouton->appuye = 1U;
  bouton->instant_appui = 0U;
  bouton->long_signale = 1U;
}

BOUTON_Evenement BOUTON_Scruter(BOUTON_HandleTypeDef *bouton, uint32_t maintenant_ms)
{
  uint8_t appuye;

  if ((bouton == NULL) || (bouton->port == NULL))
  {
    return BOUTON_AUCUN;
  }
  /* Bouton vers GND + pull-up : appuye = niveau bas */
  appuye = (HAL_GPIO_ReadPin(bouton->port, bouton->pin) == GPIO_PIN_RESET) ? 1U : 0U;
  return BOUTON_Traiter(bouton, appuye, maintenant_ms);
}

BOUTON_Evenement BOUTON_Traiter(BOUTON_HandleTypeDef *bouton, uint8_t appuye,
                                uint32_t maintenant_ms)
{
  if (bouton == NULL)
  {
    return BOUTON_AUCUN;
  }
  appuye = (appuye != 0U) ? 1U : 0U;

  /* La lecture change : on relance l'attente de stabilite (rebond) */
  if (appuye != bouton->niveau_brut)
  {
    bouton->niveau_brut = appuye;
    bouton->instant_brut = maintenant_ms;
    return BOUTON_AUCUN;
  }
  /* Soustraction non signee : reste juste quand HAL_GetTick() repasse a 0 */
  if ((maintenant_ms - bouton->instant_brut) < BOUTON_ANTI_REBOND_MS)
  {
    return BOUTON_AUCUN;
  }

  if (appuye && !bouton->appuye)                 /* debut d'appui confirme */
  {
    bouton->appuye = 1U;
    bouton->instant_appui = maintenant_ms;
    bouton->long_signale = 0U;
    return BOUTON_AUCUN;
  }
  if (appuye && !bouton->long_signale &&         /* maintenu assez longtemps */
      ((maintenant_ms - bouton->instant_appui) >= BOUTON_APPUI_LONG_MS))
  {
    bouton->long_signale = 1U;
    return BOUTON_APPUI_LONG;
  }
  if (!appuye && bouton->appuye)                 /* relachement confirme */
  {
    bouton->appuye = 0U;
    return bouton->long_signale ? BOUTON_AUCUN : BOUTON_APPUI_COURT;
  }
  return BOUTON_AUCUN;
}
