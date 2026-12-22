#!/bin/bash
# WSL: corrige el desensamblado, delimita funciones y saca los convenios de llamada (~/fae)
set -eu
R=$(cd "$(dirname "$0")/.." && pwd); F=~/fae; cd $F
[ -e zdis_orig.txt ] || mv zdis_all.txt zdis_orig.txt
sed -i 's/\tbnd /\t/' zdis_orig.txt  # prefijo MPX (F2): no hace nada, y despistaba a funcs.py y x86c.py
nice python3 $R/tools/fixtext.py fae.exe zdis_orig.txt zdis_all.txt
nice python3 $R/tools/funcs.py fae.exe zdis_all.txt gmltable.json funciones.tsv
