#!/bin/sh
# Compile et lance les tests sur PC (gcc), avec la couverture de code.
# Usage : sh Tests/lancer_tests.sh   (depuis la racine du projet)
set -e
cd "$(dirname "$0")"
mkdir -p build
rm -f build/*.gcda
gcc -std=c11 -Wall -Wextra -Werror -O0 --coverage \
    -I stub -I . -I ../Drivers_perso \
    main_tests.c hal_simulee.c test_bouton.c test_ihm.c test_lcd.c \
    ../Drivers_perso/bouton.c ../Drivers_perso/ihm.c ../Drivers_perso/lcd_hd44780.c \
    -o build/tests
./build/tests
cd build
for f in bouton ihm lcd_hd44780; do
  gcov -n "tests-$f.gcda" 2>/dev/null | grep -A1 "Drivers_perso/$f.c" || true
done
