/* Lance tous les tests sur PC et renvoie 1 si un test echoue. */
#include "mini_test.h"

int mt_nb_tests = 0;
int mt_nb_echecs = 0;

void tests_bouton(void);
void tests_ihm(void);
void tests_lcd(void);

int main(void)
{
  printf("bouton...\n");
  tests_bouton();
  printf("ihm...\n");
  tests_ihm();
  printf("lcd...\n");
  tests_lcd();
  printf("%d verifications, %d echec(s)\n", mt_nb_tests, mt_nb_echecs);
  return (mt_nb_echecs == 0) ? 0 : 1;
}
