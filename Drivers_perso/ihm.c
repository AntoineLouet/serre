/**
  ******************************************************************************
  * @file    ihm.c
  * @brief   Modes auto / manuel et texte du LCD (voir ihm.h).
  ******************************************************************************
  */

#include "ihm.h"
#include <stdio.h>
#include <string.h>

#define IHM_HUMIDITE_MAX   100U
#define IHM_LARGEUR_TEMP   10        /* colonne ou commence l'humidite */
#define IHM_TEMP_MIN       (-400)    /* -40,0 degC : limite basse du TMP235  */
#define IHM_TEMP_MAX       1500      /* 150,0 degC : limite haute du TMP235  */

/* Valeurs affichees quand aucune mesure n'est fournie */
static const IHM_Mesures IHM_MESURES_INCONNUES =
{
  0, 0U, IHM_HUMIDITE_INCONNUE, 0U, 0U, 0U
};

IHM_Etat IHM_EtatInitial(void)
{
  IHM_Etat etat = { IHM_VENTILO, { IHM_MODE_AUTO, IHM_MODE_AUTO } };
  return etat;
}

IHM_Mode IHM_ModeSuivant(IHM_Mode mode)
{
  switch (mode)
  {
    /* ARRET avant MARCHE : passer en manuel ne met jamais un equipement en route */
    case IHM_MODE_AUTO:          return IHM_MODE_MANUEL_ARRET;
    case IHM_MODE_MANUEL_ARRET:  return IHM_MODE_MANUEL_MARCHE;
    default:                     return IHM_MODE_AUTO;   /* MARCHE ou invalide */
  }
}

IHM_Etat IHM_TraiterAppui(IHM_Etat etat, IHM_Bouton bouton)
{
  IHM_Etat nouvel_etat = etat;     /* copie : l'etat recu n'est pas modifie */

  if (nouvel_etat.selection >= IHM_NB_EQUIPEMENTS)
  {
    nouvel_etat.selection = IHM_VENTILO;
  }
  if (bouton == IHM_BOUTON_SELECTION)
  {
    nouvel_etat.selection = (nouvel_etat.selection == IHM_VENTILO) ? IHM_POMPE
                                                                  : IHM_VENTILO;
  }
  else if (bouton == IHM_BOUTON_ACTION)
  {
    nouvel_etat.mode[nouvel_etat.selection] =
        IHM_ModeSuivant(nouvel_etat.mode[nouvel_etat.selection]);
  }
  return nouvel_etat;
}

/* Complete la ligne par des espaces jusqu'a 16 caracteres. */
static void IHM_Completer(char ligne[], int longueur)
{
  size_t n = (longueur < 0) ? 0U : (size_t)longueur;

  if (n > IHM_LONGUEUR_LIGNE)
  {
    n = IHM_LONGUEUR_LIGNE;
  }
  memset(&ligne[n], ' ', IHM_LONGUEUR_LIGNE - n);
  ligne[IHM_LONGUEUR_LIGNE] = '\0';
}

static void IHM_TexteTemperature(const IHM_Mesures *m, char texte[], size_t taille)
{
  int t = m->temperature;
  int a = (t < 0) ? -t : t;

  /* Hors de la plage du capteur = mesure fausse : affichee comme inconnue
     (et la ligne garde toujours ses 16 caracteres) */
  if (!m->temperature_valide || (t < IHM_TEMP_MIN) || (t > IHM_TEMP_MAX))
  {
    (void)snprintf(texte, taille, "T:--.-%cC", IHM_CARACTERE_DEGRE);
    return;
  }
  /* Le signe est ecrit a part : -0,5 degC donne bien "-0.5" */
  (void)snprintf(texte, taille, "T:%s%d.%d%cC", (t < 0) ? "-" : "",
                 a / 10, a % 10, IHM_CARACTERE_DEGRE);
}

static void IHM_TexteHumidite(const IHM_Mesures *m, char texte[], size_t taille)
{
  if (m->humidite > IHM_HUMIDITE_MAX)          /* inconnue ou capteur en defaut */
  {
    (void)snprintf(texte, taille, "H:--%%");
    return;
  }
  (void)snprintf(texte, taille, "H:%u%%", (unsigned)m->humidite);
}

void IHM_FormaterLigne1(const IHM_Mesures *mesures,
                        char ligne[IHM_LONGUEUR_LIGNE + 1U])
{
  const IHM_Mesures *m = (mesures != NULL) ? mesures : &IHM_MESURES_INCONNUES;
  char temperature[16];
  char humidite[8];
  int n;

  if (ligne == NULL)
  {
    return;
  }
  IHM_TexteTemperature(m, temperature, sizeof temperature);
  IHM_TexteHumidite(m, humidite, sizeof humidite);
  n = snprintf(ligne, IHM_LONGUEUR_LIGNE + 1U, "%-*s%s",
               IHM_LARGEUR_TEMP, temperature, humidite);
  IHM_Completer(ligne, n);
}

static char IHM_LettreMode(IHM_Mode mode)
{
  return (mode == IHM_MODE_AUTO) ? 'A' : 'M';
}

/* Etat sur 3 caracteres. "DEF" seulement si la regulation auto est en defaut :
   en manuel, on montre ce que fait vraiment l'equipement. */
static const char *IHM_TexteEtat(IHM_Mode mode, uint8_t en_marche, uint8_t en_defaut)
{
  if ((mode == IHM_MODE_AUTO) && en_defaut)
  {
    return "DEF";
  }
  return en_marche ? "ON " : "OFF";
}

void IHM_FormaterLigne2(IHM_Etat etat, const IHM_Mesures *mesures,
                        char ligne[IHM_LONGUEUR_LIGNE + 1U])
{
  const IHM_Mesures *m = (mesures != NULL) ? mesures : &IHM_MESURES_INCONNUES;
  IHM_Mode mode_v = etat.mode[IHM_VENTILO];
  IHM_Mode mode_p = etat.mode[IHM_POMPE];
  int n;

  if (ligne == NULL)
  {
    return;
  }
  n = snprintf(ligne, IHM_LONGUEUR_LIGNE + 1U, "%cV:%c %s%cP:%c %s",
               (etat.selection == IHM_VENTILO) ? '>' : ' ',
               IHM_LettreMode(mode_v), IHM_TexteEtat(mode_v, m->ventilo_en_marche, 0U),
               (etat.selection == IHM_POMPE) ? '>' : ' ',
               IHM_LettreMode(mode_p),
               IHM_TexteEtat(mode_p, m->pompe_en_marche, m->pompe_en_defaut));
  IHM_Completer(ligne, n);
}
