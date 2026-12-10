/* Tests du protocole 4 bits du LCD (lcd_hd44780.c) avec une HAL simulee :
   on relit les broches ecrites et on reconstitue ce que le HD44780 recoit
   a chaque front descendant de E. */
#include "mini_test.h"
#include "hal_simulee.h"
#include "lcd_hd44780.h"

#define MAX_QUARTETS 400U

static GPIO_TypeDef port_a = {0xAU};
static GPIO_TypeDef port_b = {0xBU};

typedef struct
{
  uint8_t valeur[MAX_QUARTETS];   /* D7..D4 */
  uint8_t rs[MAX_QUARTETS];
  uint32_t nb;
  uint8_t e_final;
} Bus;

static LCD_HandleTypeDef lcd_cable(void)
{
  LCD_HandleTypeDef lcd = {
    .rs = {&port_a, 0x8000U},
    .e  = {&port_b, 0x0002U},
    .d  = {{&port_b, 0x0200U}, {&port_b, 0x0020U},
           {&port_b, 0x0010U}, {&port_b, 0x0008U}},
  };
  return lcd;
}

static int meme_broche(const EcritureBroche *w, const LCD_Broche *b)
{
  return (w->port == b->port) && (w->pin == b->pin);
}

/* Rejoue les ecritures memorisees et relit chaque quartet transmis. */
static Bus decoder(const LCD_HandleTypeDef *lcd)
{
  Bus bus;
  uint8_t rs = 0U, e = 0U, d = 0U;
  memset(&bus, 0, sizeof bus);
  for (uint32_t i = 0U; i < hal.nb_ecritures; i++)
  {
    const EcritureBroche *w = &hal.ecritures[i];
    if (meme_broche(w, &lcd->rs)) { rs = w->niveau; }
    for (uint32_t k = 0U; k < 4U; k++)
    {
      if (meme_broche(w, &lcd->d[k]))
      {
        d = (uint8_t)((d & ~(1U << k)) | ((uint32_t)w->niveau << k));
      }
    }
    if (meme_broche(w, &lcd->e))
    {
      if ((e == 1U) && (w->niveau == 0U) && (bus.nb < MAX_QUARTETS))
      {
        bus.valeur[bus.nb] = d;
        bus.rs[bus.nb] = rs;
        bus.nb++;
      }
      e = w->niveau;
    }
  }
  bus.e_final = e;
  return bus;
}

/* Octet n (2 quartets) a partir du quartet "debut". */
static uint8_t octet(const Bus *bus, uint32_t debut, uint32_t n)
{
  uint32_t i = debut + 2U * n;
  return (uint8_t)((bus->valeur[i] << 4) | bus->valeur[i + 1U]);
}

static void test_init(void)
{
  LCD_HandleTypeDef lcd = lcd_cable();
  const uint8_t attendu[] = {0x28U, 0x08U, 0x01U, 0x06U, 0x0CU};
  hal_simulee_raz();
  VERIFIER(LCD_Init(&lcd) == HAL_OK);
  Bus bus = decoder(&lcd);
  VERIFIER(bus.nb == 4U + 2U * sizeof attendu);
  VERIFIER(bus.valeur[0] == 3U && bus.valeur[1] == 3U && bus.valeur[2] == 3U);
  VERIFIER(bus.valeur[3] == 2U);                    /* passage en 4 bits */
  for (uint32_t n = 0U; n < sizeof attendu; n++)
  {
    VERIFIER(octet(&bus, 4U, n) == attendu[n]);
    VERIFIER(bus.rs[4U + 2U * n] == 0U);            /* ce sont des commandes */
  }
  VERIFIER(hal.total_delai_ms >= 50U + 5U + 3U);   /* demarrage, init, effacement */
  VERIFIER(bus.e_final == 0U);
}

static void test_ligne_courte_completee(void)
{
  LCD_HandleTypeDef lcd = lcd_cable();
  hal_simulee_raz();
  VERIFIER(LCD_EcrireLigne(&lcd, 1U, "AB") == HAL_OK);
  Bus bus = decoder(&lcd);
  VERIFIER(bus.nb == 2U * (1U + LCD_NB_COLONNES));
  VERIFIER(octet(&bus, 0U, 0U) == 0xC0U);           /* debut de la ligne 2 */
  VERIFIER(bus.rs[0] == 0U);
  VERIFIER(octet(&bus, 0U, 1U) == 'A' && octet(&bus, 0U, 2U) == 'B');
  VERIFIER(octet(&bus, 0U, 3U) == ' ' && octet(&bus, 0U, 16U) == ' ');
  VERIFIER(bus.rs[2] == 1U && bus.rs[33] == 1U);     /* ce sont des caracteres */
}

static void test_ligne_longue_coupee(void)
{
  LCD_HandleTypeDef lcd = lcd_cable();
  hal_simulee_raz();
  VERIFIER(LCD_EcrireLigne(&lcd, 0U, "0123456789ABCDEFGHIJ") == HAL_OK);
  Bus bus = decoder(&lcd);
  VERIFIER(bus.nb == 2U * (1U + LCD_NB_COLONNES));
  VERIFIER(octet(&bus, 0U, 0U) == 0x80U);           /* debut de la ligne 1 */
  VERIFIER(octet(&bus, 0U, 16U) == 'F');            /* 16e caractere */
}

static void test_degre(void)
{
  LCD_HandleTypeDef lcd = lcd_cable();
  hal_simulee_raz();
  VERIFIER(LCD_EcrireLigne(&lcd, 0U, "\xDF") == HAL_OK);
  Bus bus = decoder(&lcd);
  VERIFIER(octet(&bus, 0U, 1U) == 0xDFU);
}

static void test_parametres_invalides(void)
{
  LCD_HandleTypeDef lcd = lcd_cable();
  LCD_HandleTypeDef incomplet = lcd_cable();
  incomplet.d[2].port = NULL;
  hal_simulee_raz();
  VERIFIER(LCD_EcrireLigne(&lcd, 2U, "x") == HAL_ERROR);
  VERIFIER(LCD_EcrireLigne(&lcd, 0U, NULL) == HAL_ERROR);
  VERIFIER(LCD_EcrireLigne(NULL, 0U, "x") == HAL_ERROR);
  VERIFIER(LCD_Init(NULL) == HAL_ERROR);
  VERIFIER(LCD_Init(&incomplet) == HAL_ERROR);
  LCD_Effacer(NULL);
  VERIFIER(hal.nb_ecritures == 0U);                  /* rien n'a ete envoye */
}

void tests_lcd(void)
{
  test_init();
  test_ligne_courte_completee();
  test_ligne_longue_coupee();
  test_degre();
  test_parametres_invalides();
}
