/* Tests de l'anti-rebond et des appuis court / long (bouton.c). */
#include "mini_test.h"
#include "hal_simulee.h"
#include "bouton.h"

#define PAS_MS    10U     /* BOUTON_Scruter appele toutes les 10 ms         */
#define T0        1000U   /* debut des scenarios, bouton deja pret           */

typedef struct
{
  int courts;
  int longs;
} Compteur;

/* Maintient un niveau de debut_ms a fin_ms (exclu) et compte les evenements. */
static Compteur maintenir(BOUTON_HandleTypeDef *b, uint8_t appuye,
                          uint32_t debut_ms, uint32_t fin_ms)
{
  Compteur c = {0, 0};
  for (uint32_t t = debut_ms; t != fin_ms; t += PAS_MS)
  {
    BOUTON_Evenement ev = BOUTON_Traiter(b, appuye, t);
    if (ev == BOUTON_APPUI_COURT) { c.courts++; }
    if (ev == BOUTON_APPUI_LONG)  { c.longs++; }
  }
  return c;
}

static BOUTON_HandleTypeDef bouton_neuf(void)
{
  static GPIO_TypeDef port = {1U};
  BOUTON_HandleTypeDef b;
  BOUTON_Init(&b, &port, 0x40U);
  return b;
}

/* Bouton relache depuis 100 ms a l'instant "debut" : pret a compter. */
static BOUTON_HandleTypeDef bouton_pret(uint32_t debut)
{
  BOUTON_HandleTypeDef b = bouton_neuf();
  (void)maintenir(&b, 0U, debut - 100U, debut);
  return b;
}

static void test_demarrage_sans_appui(void)
{
  BOUTON_HandleTypeDef b = bouton_neuf();
  Compteur repos = maintenir(&b, 0U, 0U, 500U);
  VERIFIER(repos.courts == 0 && repos.longs == 0);
  VERIFIER(b.appuye == 0U);                            /* pret a compter */
}

static void test_bouton_tenu_au_demarrage(void)
{
  /* tenu pendant le reset puis relache : rien ne doit se declencher */
  BOUTON_HandleTypeDef b = bouton_neuf();
  Compteur tenu = maintenir(&b, 1U, 0U, 3000U);
  Compteur relache = maintenir(&b, 0U, 3000U, 3200U);
  Compteur appui = maintenir(&b, 1U, 3200U, 3400U);    /* appui suivant : normal */
  Compteur fin = maintenir(&b, 0U, 3400U, 3600U);
  VERIFIER(tenu.courts + tenu.longs == 0);
  VERIFIER(relache.courts + relache.longs == 0);
  VERIFIER(appui.courts + fin.courts == 1);
}

static void test_appui_court(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur appui  = maintenir(&b, 1U, T0, T0 + 200U);
  Compteur relache = maintenir(&b, 0U, T0 + 200U, T0 + 400U);
  VERIFIER(appui.courts == 0 && appui.longs == 0);     /* signale au relachement */
  VERIFIER(relache.courts == 1 && relache.longs == 0);
}

static void test_rebonds_ignores(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur c = {0, 0};
  /* contact qui rebondit toutes les 10 ms : jamais stable 30 ms */
  for (uint32_t t = T0; t < T0 + 500U; t += PAS_MS)
  {
    BOUTON_Evenement ev = BOUTON_Traiter(&b, (uint8_t)((t / PAS_MS) % 2U), t);
    if (ev != BOUTON_AUCUN) { c.courts++; }
  }
  VERIFIER(c.courts == 0);
  VERIFIER(b.appuye == 0U);
}

static void test_appui_trop_bref(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur appui = maintenir(&b, 1U, T0, T0 + 20U);    /* 20 ms < 30 ms */
  Compteur relache = maintenir(&b, 0U, T0 + 20U, T0 + 300U);
  VERIFIER(appui.courts + appui.longs == 0);
  VERIFIER(relache.courts + relache.longs == 0);
}

static void test_appui_long(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur appui = maintenir(&b, 1U, T0, T0 + 2500U);  /* 2,5 s maintenu */
  Compteur relache = maintenir(&b, 0U, T0 + 2500U, T0 + 2700U);
  VERIFIER(appui.longs == 1);                          /* une seule fois */
  VERIFIER(appui.courts == 0);
  VERIFIER(relache.courts == 0);                       /* pas de court en plus */
}

static void test_rebond_au_relachement_apres_appui_long(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur appui = maintenir(&b, 1U, T0, T0 + 1500U);
  Compteur c = {0, 0};
  for (uint32_t t = T0 + 1500U; t < T0 + 1560U; t += PAS_MS)
  {
    c.courts += (BOUTON_Traiter(&b, (uint8_t)((t / PAS_MS) % 2U), t) != BOUTON_AUCUN);
  }
  Compteur relache = maintenir(&b, 0U, T0 + 1560U, T0 + 1800U);
  VERIFIER(appui.longs == 1);
  VERIFIER(c.courts == 0 && relache.courts == 0 && relache.longs == 0);
}

static void test_deux_appuis_successifs(void)
{
  BOUTON_HandleTypeDef b = bouton_pret(T0);
  Compteur total = {0, 0};
  for (int i = 0; i < 2; i++)
  {
    uint32_t t = T0 + (uint32_t)i * 400U;
    Compteur a = maintenir(&b, 1U, t, t + 200U);
    Compteur r = maintenir(&b, 0U, t + 200U, t + 400U);
    total.courts += a.courts + r.courts;
    total.longs += a.longs + r.longs;
  }
  VERIFIER(total.courts == 2);
  VERIFIER(total.longs == 0);
}

static void test_debordement_horloge(void)
{
  /* HAL_GetTick() repasse a 0 apres environ 49 jours */
  uint32_t t = 0xFFFFFF9CU;                            /* 100 ms avant 0 */
  BOUTON_HandleTypeDef b = bouton_pret(t);
  Compteur a = maintenir(&b, 1U, t, t + 200U);
  Compteur r = maintenir(&b, 0U, t + 200U, t + 400U);
  VERIFIER(a.courts + r.courts == 1);

  b = bouton_pret(t);                                  /* appui long a cheval */
  a = maintenir(&b, 1U, t, t + 1500U);
  VERIFIER(a.longs == 1);
}

static void test_scruter_lit_la_broche(void)
{
  BOUTON_HandleTypeDef b = bouton_neuf();
  int courts = 0;
  hal_simulee_raz();                                   /* relache (pull-up) */
  for (uint32_t t = 0U; t < 200U; t += PAS_MS)
  {
    courts += (BOUTON_Scruter(&b, t) == BOUTON_APPUI_COURT);
  }
  hal.niveau_lu = GPIO_PIN_RESET;                      /* appuye (vers GND) */
  for (uint32_t t = 200U; t < 400U; t += PAS_MS)
  {
    courts += (BOUTON_Scruter(&b, t) == BOUTON_APPUI_COURT);
  }
  hal.niveau_lu = GPIO_PIN_SET;                        /* relache */
  for (uint32_t t = 400U; t < 600U; t += PAS_MS)
  {
    courts += (BOUTON_Scruter(&b, t) == BOUTON_APPUI_COURT);
  }
  VERIFIER(courts == 1);
}

static void test_pointeurs_nuls(void)
{
  BOUTON_HandleTypeDef b;
  BOUTON_Init(NULL, NULL, 0U);
  BOUTON_Init(&b, NULL, 0U);
  VERIFIER(BOUTON_Traiter(NULL, 1U, 0U) == BOUTON_AUCUN);
  VERIFIER(BOUTON_Scruter(NULL, 0U) == BOUTON_AUCUN);
  VERIFIER(BOUTON_Scruter(&b, 0U) == BOUTON_AUCUN);    /* port non renseigne */
}

void tests_bouton(void)
{
  test_demarrage_sans_appui();
  test_bouton_tenu_au_demarrage();
  test_appui_court();
  test_rebonds_ignores();
  test_appui_trop_bref();
  test_appui_long();
  test_rebond_au_relachement_apres_appui_long();
  test_deux_appuis_successifs();
  test_debordement_horloge();
  test_scruter_lit_la_broche();
  test_pointeurs_nuls();
}
