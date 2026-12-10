/**
  ******************************************************************************
  * @file    bouton.h
  * @brief   Lecture d'un bouton poussoir avec anti-rebond (appui court / long).
  *
  * Le bouton relie la broche a GND. La resistance de tirage interne
  * (pull-up, reglee dans CubeMX) maintient la broche a 1 au repos :
  * bouton appuye = niveau 0.
  *
  * Cablage (Nucleo-G031K8) :
  *   Bouton SELECTION : A6 = PA6 (label CubeMX BTN_SELECTION) <-> GND
  *   Bouton ACTION    : A7 = PA7 (label CubeMX BTN_ACTION)    <-> GND
  *
  * Non bloquant : appeler BOUTON_Scruter() regulierement (toutes les 10 ms).
  *   - appui court : signale au relachement, si le bouton n'a pas ete
  *     maintenu BOUTON_APPUI_LONG_MS ;
  *   - appui long  : signale une seule fois, des que la duree est atteinte
  *     (reserve au futur menu de reglage des seuils) ;
  *   - un bouton deja tenu au demarrage est ignore jusqu'a son relachement.
  *
  ******************************************************************************
  */

#ifndef BOUTON_H
#define BOUTON_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define BOUTON_ANTI_REBOND_MS   30U     /* lecture stable pendant 30 ms = vraie */
#define BOUTON_APPUI_LONG_MS    1000U   /* maintenu 1 s = appui long             */

typedef enum
{
  BOUTON_AUCUN = 0,       /* rien de nouveau                     */
  BOUTON_APPUI_COURT,     /* relache avant BOUTON_APPUI_LONG_MS  */
  BOUTON_APPUI_LONG       /* maintenu BOUTON_APPUI_LONG_MS       */
} BOUTON_Evenement;

typedef struct
{
  GPIO_TypeDef *port;       /* port de la broche du bouton                 */
  uint16_t pin;             /* broche du bouton                            */
  uint8_t  niveau_brut;     /* derniere lecture : 1 = appuye               */
  uint32_t instant_brut;    /* instant du dernier changement de lecture    */
  uint8_t  appuye;          /* etat apres anti-rebond : 1 = appuye         */
  uint32_t instant_appui;   /* debut de l'appui confirme (ms)              */
  uint8_t  long_signale;    /* 1 si l'appui long en cours a ete signale    */
} BOUTON_HandleTypeDef;


  // @brief  Associe le bouton a sa broche (deja en entree avec pull-up).

void BOUTON_Init(BOUTON_HandleTypeDef *bouton, GPIO_TypeDef *port, uint16_t pin);


  // @brief  Lit la broche et renvoie l'evenement eventuel.
  // @param  maintenant_ms  HAL_GetTick()

BOUTON_Evenement BOUTON_Scruter(BOUTON_HandleTypeDef *bouton, uint32_t maintenant_ms);


  // @brief  Coeur de l'anti-rebond, sans acces materiel (teste sur PC).
  // @param  appuye  1 si la broche indique un appui, 0 sinon

BOUTON_Evenement BOUTON_Traiter(BOUTON_HandleTypeDef *bouton, uint8_t appuye,
                                uint32_t maintenant_ms);

#ifdef __cplusplus
}
#endif

#endif /* BOUTON_H */
