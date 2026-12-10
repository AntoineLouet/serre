/* Mini cadre de test : aucune dependance, compile avec gcc sur PC. */
#ifndef MINI_TEST_H
#define MINI_TEST_H

#include <stdio.h>
#include <string.h>

extern int mt_nb_tests;
extern int mt_nb_echecs;

#define VERIFIER(cond) do {                                              \
    mt_nb_tests++;                                                       \
    if (!(cond)) {                                                       \
      mt_nb_echecs++;                                                    \
      printf("  ECHEC %s:%d : %s\n", __FILE__, __LINE__, #cond);         \
    }                                                                    \
  } while (0)

#define VERIFIER_TEXTE(attendu, obtenu) do {                             \
    mt_nb_tests++;                                                       \
    if (strcmp((attendu), (obtenu)) != 0) {                              \
      mt_nb_echecs++;                                                    \
      printf("  ECHEC %s:%d : attendu \"%s\", obtenu \"%s\"\n",          \
             __FILE__, __LINE__, (attendu), (obtenu));                   \
    }                                                                    \
  } while (0)

#endif /* MINI_TEST_H */
