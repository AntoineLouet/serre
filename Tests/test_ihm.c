/* Tests des modes auto / manuel et du texte du LCD (ihm.c). */
#include "mini_test.h"
#include "ihm.h"

static IHM_Mesures mesures(int16_t t, uint8_t h, uint8_t v, uint8_t p, uint8_t def)
{
  IHM_Mesures m = {t, 1U, h, v, p, def};
  return m;
}

static void test_etat_initial(void)
{
  IHM_Etat e = IHM_EtatInitial();
  VERIFIER(e.selection == IHM_VENTILO);
  VERIFIER(e.mode[IHM_VENTILO] == IHM_MODE_AUTO);
  VERIFIER(e.mode[IHM_POMPE] == IHM_MODE_AUTO);
}

static void test_cycle_des_modes(void)
{
  /* ARRET avant MARCHE : passer en manuel ne met jamais la pompe en route */
  VERIFIER(IHM_ModeSuivant(IHM_MODE_AUTO) == IHM_MODE_MANUEL_ARRET);
  VERIFIER(IHM_ModeSuivant(IHM_MODE_MANUEL_ARRET) == IHM_MODE_MANUEL_MARCHE);
  VERIFIER(IHM_ModeSuivant(IHM_MODE_MANUEL_MARCHE) == IHM_MODE_AUTO);
  VERIFIER(IHM_ModeSuivant((IHM_Mode)42) == IHM_MODE_AUTO);   /* valeur folle */
}

static void test_bouton_selection(void)
{
  IHM_Etat e0 = IHM_EtatInitial();
  IHM_Etat e1 = IHM_TraiterAppui(e0, IHM_BOUTON_SELECTION);
  IHM_Etat e2 = IHM_TraiterAppui(e1, IHM_BOUTON_SELECTION);
  VERIFIER(e1.selection == IHM_POMPE);
  VERIFIER(e2.selection == IHM_VENTILO);
  VERIFIER(e0.selection == IHM_VENTILO);                     /* e0 intact */
}

static void test_bouton_action_change_l_equipement_choisi(void)
{
  IHM_Etat e = IHM_EtatInitial();
  e = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);                /* V : MANUEL ARRET  */
  VERIFIER(e.mode[IHM_VENTILO] == IHM_MODE_MANUEL_ARRET);
  VERIFIER(e.mode[IHM_POMPE] == IHM_MODE_AUTO);
  e = IHM_TraiterAppui(e, IHM_BOUTON_SELECTION);
  e = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);                /* P : MANUEL ARRET  */
  e = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);                /* P : MANUEL MARCHE */
  VERIFIER(e.mode[IHM_POMPE] == IHM_MODE_MANUEL_MARCHE);
  VERIFIER(e.mode[IHM_VENTILO] == IHM_MODE_MANUEL_ARRET);
}

static void test_valeurs_invalides(void)
{
  IHM_Etat e = IHM_EtatInitial();
  IHM_Etat f = IHM_TraiterAppui(e, (IHM_Bouton)7);
  VERIFIER(f.selection == e.selection && f.mode[0] == e.mode[0] && f.mode[1] == e.mode[1]);
  e.selection = (IHM_Equipement)9;                           /* selection corrompue */
  f = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);
  VERIFIER(f.selection == IHM_VENTILO);
  VERIFIER(f.mode[IHM_VENTILO] == IHM_MODE_MANUEL_ARRET);
}

static void test_ligne1(void)
{
  char l[IHM_LONGUEUR_LIGNE + 1U];
  IHM_Mesures m = mesures(225, 45U, 0U, 0U, 0U);
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:22.5\xDF" "C  H:45% ", l);
  m = mesures(-5, 100U, 0U, 0U, 0U);                          /* -0,5 degC */
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:-0.5\xDF" "C  H:100%", l);
  m = mesures(1000, 0U, 0U, 0U, 0U);
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:100.0\xDF" "C H:0%  ", l);
  m = mesures(-400, IHM_HUMIDITE_INCONNUE, 0U, 0U, 0U);
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:-40.0\xDF" "C H:--% ", l);
  m = mesures(1500, 100U, 0U, 0U, 0U);                       /* 150 degC, 100 % */
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:150.0\xDF" "C H:100%", l);
}

static void test_ligne1_temperature_hors_plage(void)
{
  char l[IHM_LONGUEUR_LIGNE + 1U];
  IHM_Mesures m = mesures(1501, 100U, 0U, 0U, 0U);
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:--.-\xDF" "C  H:100%", l);
  m = mesures(-32768, 100U, 0U, 0U, 0U);                     /* pire cas int16 */
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:--.-\xDF" "C  H:100%", l);
}

static void test_ligne1_sans_mesure(void)
{
  char l[IHM_LONGUEUR_LIGNE + 1U];
  IHM_Mesures m = mesures(0, 150U, 0U, 0U, 0U);
  m.temperature_valide = 0U;
  IHM_FormaterLigne1(&m, l);
  VERIFIER_TEXTE("T:--.-\xDF" "C  H:--% ", l);
  IHM_FormaterLigne1(NULL, l);
  VERIFIER_TEXTE("T:--.-\xDF" "C  H:--% ", l);
  IHM_FormaterLigne1(&m, NULL);                              /* ne plante pas */
  VERIFIER(strlen(l) == IHM_LONGUEUR_LIGNE);
}

static void test_ligne2(void)
{
  char l[IHM_LONGUEUR_LIGNE + 1U];
  IHM_Etat e = IHM_EtatInitial();
  IHM_Mesures m = mesures(225, 45U, 1U, 0U, 0U);
  IHM_FormaterLigne2(e, &m, l);
  VERIFIER_TEXTE(">V:A ON  P:A OFF", l);
  e = IHM_TraiterAppui(e, IHM_BOUTON_SELECTION);
  e = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);                /* P : MANUEL ARRET  */
  e = IHM_TraiterAppui(e, IHM_BOUTON_ACTION);                /* P : MANUEL MARCHE */
  m = mesures(225, 45U, 0U, 1U, 0U);
  IHM_FormaterLigne2(e, &m, l);
  VERIFIER_TEXTE(" V:A OFF>P:M ON ", l);
}

static void test_ligne2_defaut_pompe(void)
{
  char l[IHM_LONGUEUR_LIGNE + 1U];
  IHM_Etat e = IHM_EtatInitial();
  IHM_Mesures m = mesures(225, 45U, 0U, 0U, 1U);
  IHM_FormaterLigne2(e, &m, l);
  VERIFIER_TEXTE(">V:A OFF P:A DEF", l);                    /* defaut en auto */
  e.mode[IHM_POMPE] = IHM_MODE_MANUEL_ARRET;
  IHM_FormaterLigne2(e, &m, l);
  VERIFIER_TEXTE(">V:A OFF P:M OFF", l);                    /* en manuel : etat reel */
  IHM_FormaterLigne2(e, NULL, l);
  VERIFIER_TEXTE(">V:A OFF P:M OFF", l);
  IHM_FormaterLigne2(e, &m, NULL);                           /* ne plante pas */
}

void tests_ihm(void)
{
  test_etat_initial();
  test_cycle_des_modes();
  test_bouton_selection();
  test_bouton_action_change_l_equipement_choisi();
  test_valeurs_invalides();
  test_ligne1();
  test_ligne1_temperature_hors_plage();
  test_ligne1_sans_mesure();
  test_ligne2();
  test_ligne2_defaut_pompe();
}
