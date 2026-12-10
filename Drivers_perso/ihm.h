/**
  ******************************************************************************
  * @file    ihm.h
  * @brief   Interface utilisateur locale : modes auto / manuel du ventilateur
  *          et de la pompe, et texte des deux lignes du LCD.
  *
  * Ce module ne touche pas au materiel : il calcule seulement le nouvel etat
  * apres un appui et le texte a afficher. Il est donc teste sur PC.
  *
  * Boutons :
  *   SELECTION : choisit l'equipement (le ">" passe de V a P, puis revient)
  *   ACTION    : change le mode de l'equipement choisi :
  *               AUTO -> MANUEL ARRET -> MANUEL MARCHE -> AUTO ...
  *               (ARRET d'abord : passer en manuel ne lance jamais la pompe)
  *
  * Ecran (16 caracteres par ligne) :
  *   ligne 1 : "T:22.5°C  H:45%"
  *   ligne 2 : ">V:A ON  P:M OFF"   (A = auto, M = manuel, DEF = defaut pompe)
  *
  ******************************************************************************
  */

#ifndef IHM_H
#define IHM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define IHM_LONGUEUR_LIGNE      16U     /* caracteres par ligne du LCD           */
#define IHM_HUMIDITE_INCONNUE   0xFFU   /* = CAPTEUR_HUMIDITE_ERREUR             */
#define IHM_CARACTERE_DEGRE     ((char)0xDF)  /* "°" dans la ROM du HD44780     */

typedef enum
{
  IHM_VENTILO = 0,
  IHM_POMPE,
  IHM_NB_EQUIPEMENTS
} IHM_Equipement;

typedef enum
{
  IHM_MODE_AUTO = 0,        /* la regulation decide                  */
  IHM_MODE_MANUEL_MARCHE,   /* force en marche par l'utilisateur     */
  IHM_MODE_MANUEL_ARRET     /* force a l'arret par l'utilisateur     */
} IHM_Mode;

typedef enum
{
  IHM_BOUTON_SELECTION = 0,
  IHM_BOUTON_ACTION
} IHM_Bouton;

typedef struct
{
  IHM_Equipement selection;             /* equipement montre par le ">" */
  IHM_Mode mode[IHM_NB_EQUIPEMENTS];    /* mode de chaque equipement    */
} IHM_Etat;

typedef struct
{
  int16_t temperature;          /* dixiemes de degC (225 = 22,5 degC)       */
  uint8_t temperature_valide;   /* 0 tant qu'aucune mesure n'a reussi        */
  uint8_t humidite;             /* 0..100 %, ou IHM_HUMIDITE_INCONNUE        */
  uint8_t ventilo_en_marche;    /* etat reel du ventilateur                  */
  uint8_t pompe_en_marche;      /* etat reel de la pompe                     */
  uint8_t pompe_en_defaut;      /* 1 si l'arrosage auto est en defaut        */
} IHM_Mesures;


  // @brief  Etat au demarrage : tout en AUTO, ventilateur selectionne.

IHM_Etat IHM_EtatInitial(void);


  // @brief  Mode qui suit : AUTO -> MANUEL ARRET -> MANUEL MARCHE -> AUTO.

IHM_Mode IHM_ModeSuivant(IHM_Mode mode);


  // @brief  Nouvel etat apres un appui court (l'etat recu n'est pas modifie).

IHM_Etat IHM_TraiterAppui(IHM_Etat etat, IHM_Bouton bouton);


  // @brief  Ligne 1 : temperature et humidite (16 caracteres + '\0').

void IHM_FormaterLigne1(const IHM_Mesures *mesures,
                        char ligne[IHM_LONGUEUR_LIGNE + 1U]);


  // @brief  Ligne 2 : selection, mode et etat des equipements (16 car. + '\0').

void IHM_FormaterLigne2(IHM_Etat etat, const IHM_Mesures *mesures,
                        char ligne[IHM_LONGUEUR_LIGNE + 1U]);

#ifdef __cplusplus
}
#endif

#endif /* IHM_H */
