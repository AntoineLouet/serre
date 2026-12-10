/**
  ******************************************************************************
  * @file    lcd_hd44780.c
  * @brief   Pilote LCD HD44780 en mode 4 bits, ecriture seule (voir le .h).
  ******************************************************************************
  */

#include "lcd_hd44780.h"

/* Commandes du HD44780 (datasheet Hitachi, tableau 6) */
#define LCD_CMD_EFFACER         0x01U
#define LCD_CMD_MODE_ENTREE     0x06U   /* curseur vers la droite, sans decalage  */
#define LCD_CMD_AFFICHAGE_OFF   0x08U
#define LCD_CMD_AFFICHAGE_ON    0x0CU   /* affichage on, curseur et clignotement off */
#define LCD_CMD_FONCTION        0x28U   /* 4 bits, 2 lignes, caracteres 5x8      */
#define LCD_CMD_ADRESSE         0x80U   /* + adresse DDRAM de la case visee       */
#define LCD_ADRESSE_LIGNE_2     0x40U

/* Durees, avec marge. Datasheet : 37 us par commande et 1,52 ms pour effacer
   a 270 kHz ; un module lent (oscillateur a 190 kHz) met 52 us et 2,2 ms. */
#define LCD_DELAI_DEMARRAGE_MS  50U     /* attente apres la mise sous tension */
#define LCD_DELAI_INIT_MS       5U      /* > 4,1 ms apres le 1er quartet 0x3   */
#define LCD_DELAI_INIT_US       150U    /* > 100 us apres les quartets suivants */
#define LCD_DELAI_COMMANDE_US   100U
#define LCD_DELAI_EFFACER_MS    3U
#define LCD_DELAI_IMPULSION_US  1U      /* E a 1 pendant au moins 450 ns       */

/* Attente active courte. Chaque tour de boucle prend au moins 4 cycles sur
   le Cortex-M0+ : la duree reelle est donc toujours >= a celle demandee. */
static void LCD_AttendreUs(uint32_t us)
{
  volatile uint32_t tours = (us * (SystemCoreClock / 1000000U)) / 4U + 1U;

  while (tours > 0U)
  {
    tours--;
  }
}

static void LCD_EcrireBroche(const LCD_Broche *broche, uint8_t niveau)
{
  HAL_GPIO_WritePin(broche->port, broche->pin, niveau ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* Pose 4 bits sur D4..D7 puis une impulsion sur E : le LCD lit au front
   descendant. */
static void LCD_EnvoyerQuartet(LCD_HandleTypeDef *lcd, uint8_t quartet)
{
  for (uint32_t i = 0U; i < 4U; i++)
  {
    LCD_EcrireBroche(&lcd->d[i], (uint8_t)((quartet >> i) & 1U));
  }
  LCD_EcrireBroche(&lcd->e, 1U);
  LCD_AttendreUs(LCD_DELAI_IMPULSION_US);
  LCD_EcrireBroche(&lcd->e, 0U);
  LCD_AttendreUs(LCD_DELAI_IMPULSION_US);
}

/* Envoie un octet en deux quartets (poids forts d'abord). */
static void LCD_EnvoyerOctet(LCD_HandleTypeDef *lcd, uint8_t octet, uint8_t est_caractere)
{
  LCD_EcrireBroche(&lcd->rs, est_caractere);
  LCD_EnvoyerQuartet(lcd, (uint8_t)(octet >> 4));
  LCD_EnvoyerQuartet(lcd, (uint8_t)(octet & 0x0FU));
  LCD_AttendreUs(LCD_DELAI_COMMANDE_US);
}

static uint8_t LCD_EstCable(const LCD_HandleTypeDef *lcd)
{
  if ((lcd == NULL) || (lcd->rs.port == NULL) || (lcd->e.port == NULL))
  {
    return 0U;
  }
  for (uint32_t i = 0U; i < 4U; i++)
  {
    if (lcd->d[i].port == NULL)
    {
      return 0U;
    }
  }
  return 1U;
}

HAL_StatusTypeDef LCD_Init(LCD_HandleTypeDef *lcd)
{
  if (!LCD_EstCable(lcd))
  {
    return HAL_ERROR;
  }
  LCD_EcrireBroche(&lcd->rs, 0U);
  LCD_EcrireBroche(&lcd->e, 0U);
  HAL_Delay(LCD_DELAI_DEMARRAGE_MS);

  /* "Initialisation par instructions" (datasheet, figure 24) : trois fois
     0x3 puis 0x2. Marche quel que soit l'etat de depart de l'afficheur
     (par exemple apres un reset de la Nucleo sans couper le 5 V). */
  LCD_EnvoyerQuartet(lcd, 0x3U);
  HAL_Delay(LCD_DELAI_INIT_MS);
  LCD_EnvoyerQuartet(lcd, 0x3U);
  LCD_AttendreUs(LCD_DELAI_INIT_US);
  LCD_EnvoyerQuartet(lcd, 0x3U);
  LCD_AttendreUs(LCD_DELAI_INIT_US);
  LCD_EnvoyerQuartet(lcd, 0x2U);
  LCD_AttendreUs(LCD_DELAI_INIT_US);

  LCD_EnvoyerOctet(lcd, LCD_CMD_FONCTION, 0U);
  LCD_EnvoyerOctet(lcd, LCD_CMD_AFFICHAGE_OFF, 0U);
  LCD_Effacer(lcd);
  LCD_EnvoyerOctet(lcd, LCD_CMD_MODE_ENTREE, 0U);
  LCD_EnvoyerOctet(lcd, LCD_CMD_AFFICHAGE_ON, 0U);
  return HAL_OK;
}

void LCD_Effacer(LCD_HandleTypeDef *lcd)
{
  if (!LCD_EstCable(lcd))
  {
    return;
  }
  LCD_EnvoyerOctet(lcd, LCD_CMD_EFFACER, 0U);
  HAL_Delay(LCD_DELAI_EFFACER_MS);
}

HAL_StatusTypeDef LCD_EcrireLigne(LCD_HandleTypeDef *lcd, uint8_t ligne,
                                  const char *texte)
{
  const char *p = texte;

  if (!LCD_EstCable(lcd) || (texte == NULL) || (ligne >= LCD_NB_LIGNES))
  {
    return HAL_ERROR;
  }
  LCD_EnvoyerOctet(lcd, (uint8_t)(LCD_CMD_ADRESSE | ((ligne == 0U) ? 0x00U
                                                    : LCD_ADRESSE_LIGNE_2)), 0U);
  for (uint32_t colonne = 0U; colonne < LCD_NB_COLONNES; colonne++)
  {
    char c = ' ';                      /* apres la fin du texte : des espaces */
    if (*p != '\0')
    {
      c = *p;
      p++;
    }
    LCD_EnvoyerOctet(lcd, (uint8_t)c, 1U);
  }
  return HAL_OK;
}
