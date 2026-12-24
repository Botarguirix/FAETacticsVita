#!/bin/bash
# Arnes de PC (H2), paso 2 en MSYS2 MINGW32 (gcc de 32 bits): compila work/h2/c y enlaza fae_h2.exe.
# Uso (Git Bash, desde la raiz del repo):
#   MSYSTEM=MINGW32 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -lc 'bash tools/h2/build.sh 6 C:/ruta/python.exe'
# Solo se recompila lo que cambia (el .c o x86rt.h son mas nuevos que el .o).
set -u
NP=${1:-4}
W=work/h2; O=$W/o; LOG=$W/build.log
mkdir -p "$O"; : > "$LOG"
# que se compara con el motor: VARP (variables) y VALP (valores); vacio = nada. Tambien sirve un archivo work/h2/varp
VARP=${VARP-$(cat $W/varp 2>/dev/null || echo -DVARIABLES_PRUEBA)}; VALP=${VALP-$(cat $W/valp 2>/dev/null || echo -DVARIABLES_PRUEBA)}; CADP=${CADP-$(cat $W/cadp 2>/dev/null || echo -DCADENAS_PRUEBA)}
# compila.py (Python de Windows): un proceso por archivo y cabecera precompilada; el bucle de bash tardaba varias veces mas
"${2:?ruta del python de Windows}" tools/h2/compila.py "$(cygpath -m "$(command -v gcc)")" "$NP" | tee -a "$LOG"; [ "${PIPESTATUS[0]}" = 0 ] || exit 1
H="-O1 -fno-strict-aliasing -Wall -Wno-unused-function -DX86_TLS=__thread -DX86_TRACE_ON -I tools"
gcc $H -c tools/h2/h2.c -o $W/h2.o && gcc $H -c tools/h2/h2_present.c -o $W/h2_present.o && gcc $H -c tools/vita_run/pool.c -o $W/pool.o && gcc $H -c tools/h2/h2_d3dlog.c -o $W/h2_d3dlog.o && gcc -c tools/h2/h2_asm.S -o $W/h2_asm.o &&
gcc $H -c tools/imgload.c -o $W/imgload.o && gcc $H -c tools/h2/h2_files.c -o $W/h2_files.o && gcc $H -c tools/comun/virtwin.c -o $W/virtwin.o &&
gcc $H -w -DH2_IMPORTS -c $W/dispatch.c -o $W/dispatch.o &&
gcc $H -w -c $W/h2_imports.c -o $W/h2_imports.o && gcc $H -w -c $W/h2_entries.c -o $W/h2_entries.o || exit 1
# solo los objetos con su .c (al reorganizar funciones entre archivos quedan .o huerfanos)
for o in $O/*.o; do b=${o##*/}; [ -e "$W/c/${b%.o}.c" ] || rm -f "$o"; done  # sin procesos: basename tardaba minutos
ls $W/c/*.c | sed "s#^$W/c/#$O/#; s#\.c\$#.o#" > $W/objs.txt
# guiones aligerados (tools/aligera.py); ALIGERA=0: tal como salen del traductor
if [ "${ALIGERA:-1}" = 1 ]; then
  VP=${VARP# }; [ "$(cat $W/alig.op 2>/dev/null)" = "op$VP" ] || rm -rf $W/alig_o
  mkdir -p $W/alig_o; echo "op$VP" > $W/alig.op
  "$2" -I tools/aligera.py $W/c work/gmltable.json tools/aligerar.txt $W/alig > $W/alig.txt || exit 1
  "$2" tools/h2/compila.py "$(cygpath -m "$(command -v gcc)")" "$NP" $W/alig $W/alig_o $VP | tee -a "$LOG"; [ "${PIPESTATUS[0]}" = 0 ] || exit 1
  awk -v W="$W" 'NR==FNR{a[$1]=1;next}{b=$0;sub(/.*\//,"",b);sub(/\.o$/,"",b);print (b in a)?W"/alig_o/"b".o":$0}' $W/alig.txt $W/objs.txt > $W/objs2.txt && mv $W/objs2.txt $W/objs.txt
fi
[ "${ALIGERA:-1}" = 1 ] && export ALIG=$W/alig; bash tools/engine_over.sh "gcc $H -w" $W/c $W/objs.txt $W/over 2b02030 2b25fb0 2ab7420 29b67f0 29b3990 2b23800 2978f80 2979f90 2be2bdb 4032e0 29afee0 29732f0 2979200 2993e00 401070 401570 403700 4091c0 409070 2998c70 2997110 2996150 29c1ac0 29980f0 4011d0 29968d0 297a090 297b7d0 29d20b0 29d2240 29d24a0 29d23d0 2c0fade 2bfa5ea 2bef024 2c0366f 2c10040 2ab0490 42b480 4093e0 4033a0 409300 409370 42b3e0 403410 29b57a0 2998db0 29c1a40 29c1cc0 253d440 2507c30 27b9650 265ad40 2695610 2652940 2ab5e60 2a86e80 2ab6eb0 2bdf6e0 2be0030 287d8a0 2775ed0 29c3200 2abd880 || exit 1
gcc $H -c tools/comun/sin_steam.c -o $W/sin_steam.o || exit 1
gcc $H -c tools/comun/botones.c -o $W/botones.o || exit 1
gcc $H $VARP -c tools/comun/variables.c -o $W/variables.o || exit 1
gcc $H $VALP -c tools/comun/valores.c -o $W/valores.o || exit 1
gcc $H $VALP -c tools/comun/llamadas.c -o $W/llamadas.o || exit 1
gcc $H $VALP -c tools/comun/mates.c -o $W/mates.o || exit 1
gcc $H $VALP -msse2 -mfpmath=sse -c tools/comun/texto.c -o $W/texto.o || exit 1
gcc $H -O2 -c tools/comun/memoria.c -o $W/memoria.o || exit 1
gcc $H -c tools/h2/h2_dif.c -o $W/h2_dif.o || exit 1
gcc $H -c tools/comun/atajos.c -o $W/atajos.o && gcc $H -c tools/comun/calma.c -o $W/calma.o || exit 1
gcc $H $CADP -c tools/comun/cadenas.c -o $W/cadenas.o || exit 1
t0=$(date +%s)
gcc -o $W/fae_h2.exe -Wl,-Map=$W/fae_h2.map -Wl,--large-address-aware $W/h2.o $W/h2_present.o $W/pool.o $W/h2_d3dlog.o $W/h2_asm.o $W/imgload.o $W/h2_files.o $W/virtwin.o $W/sin_steam.o $W/cadenas.o $W/botones.o $W/variables.o $W/valores.o $W/atajos.o $W/calma.o $W/llamadas.o $W/memoria.o $W/mates.o $W/texto.o $W/h2_dif.o \
    $W/dispatch.o $W/h2_imports.o $W/h2_entries.o @$W/objs.txt -ld3d11 -ldxguid -lwinmm 2>&1 | head -30
echo "== enlace $(( $(date +%s) - t0 )) s: $(ls -la $W/fae_h2.exe 2>/dev/null | awk '{print $5}') bytes" | tee -a "$LOG"
