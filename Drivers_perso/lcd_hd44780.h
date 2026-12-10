/**
  ******************************************************************************
  * @file    lcd_hd44780.h
  * @brief   Pilote d'un afficheur LCD 2x16 a controleur HD44780, en mode 4 bits.
  *
  * L'afficheur est commande en ecriture seule : RW est relie a GND, on ne
  * lit donc jamais le drapeau "occupe" et on attend des durees fixes
  * (avec marge par rapport a la datasheet).
  * Niveaux : le LCD est alimente en 5 V et commande en 3,3 V. Comme il ne
  * fait que recevoir, aucune tension 5 V ne revient vers la Nucleo.
  * Un vrai HD44780U reconnait un 1 a partir de 2,2 V : ca marche. Certains
  * clones (ST7066U...) demandent 0,7 x VDD = 3,5 V : hors specification,
  * ca marche souvent quand meme. Si l'ecran reste vide ou affiche des
  * caracteres bizarres alors que le contraste est bon, penser a ce point
  * (solution : un 74HCT245 entre la Nucleo et le LCD).
  *
  * Cablage (Nucleo-G031K8) :
  *   RS -> D2  = PA15 (label CubeMX LCD_RS)
  *   E  -> D3  = PB1  (label CubeMX LCD_E)
  *   D4 -> D10 = PB9  (label CubeMX LCD_D4)
  *   D5 -> D11 = PB5  (label CubeMX LCD_D5)
  *   D6 -> D12 = PB4  (label CubeMX LCD_D6)
  *   D7 -> D13 = PB3  (label CubeMX LCD_D7)
  *   RW -> GND, VSS -> GND, VDD -> 5 V
  *   V0 -> curseur d'un potentiometre 10 kOhm entre 5 V et GND (contraste)
  *   A  -> 5 V par une resistance de 220 Ohm, K -> GND (retroeclairage)
  *
  ******************************************************************************
  */

#ifndef LCD_HD44780_H
#define LCD_HD44780_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define LCD_NB_COLONNES   16U
#define LCD_NB_LIGNES     2U

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
} LCD_Broche;

typedef struct
{
  LCD_Broche rs;        /* 0 = commande, 1 = caractere   */
  LCD_Broche e;         /* front descendant = lecture    */
  LCD_Broche d[4];      /* d[0] = D4 ... d[3] = D7       */
} LCD_HandleTypeDef;


  // @brief  Initialise l'afficheur : 4 bits, 2 lignes, efface, curseur cache.
  // @note   Bloquant environ 60 ms (attente de la mise sous tension).
  //         Les broches doivent deja etre en sortie (MX_GPIO_Init).
  // @retval HAL_ERROR si le handle ou une broche n'est pas renseigne

HAL_StatusTypeDef LCD_Init(LCD_HandleTypeDef *lcd);


  // @brief  Efface tout l'ecran (bloquant environ 2 ms).

void LCD_Effacer(LCD_HandleTypeDef *lcd);


  // @brief  Ecrit une ligne entiere : le texte est complete par des espaces
  //         (ou coupe) a 16 caracteres. Pas d'effacement, donc pas de
  //         clignotement quand on rafraichit.
  // @param  ligne  0 = ligne du haut, 1 = ligne du bas
  // @retval HAL_ERROR si un parametre est invalide

HAL_StatusTypeDef LCD_EcrireLigne(LCD_HandleTypeDef *lcd, uint8_t ligne,
                                  const char *texte);

#ifdef __cplusplus
}
#endif

#endif /* LCD_HD44780_H */
