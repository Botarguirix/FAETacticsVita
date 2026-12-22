#!/bin/bash
# Arnes de PC (H2), paso 2 en MSYS2 MINGW32 (gcc de 32 bits): compila work/h2/c y enlaza fae_h2.exe.
# Uso (Git Bash, desde la raiz del repo):
#   MSYSTEM=MINGW32 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -lc 'bash tools/h2/build.sh 6 C:/ruta/python.exe'
# Solo se recompila lo que cambia (el .c o x86rt.h son mas nuevos que el .o).
set -u
NP=${1:-4}
W=work/h2; O=$W/o; LOG=$W/build.log
mkdir -p "$O"; : > "$LOG"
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
bash tools/engine_over.sh "gcc $H -w" $W/c $W/objs.txt $W/over 2b02030 2b25fb0 2ab7420 29b67f0 29b3990 2b23800 2978f80 2979f90 2be2bdb || exit 1
gcc $H -c tools/comun/sin_steam.c -o $W/sin_steam.o || exit 1
gcc $H -c tools/comun/botones.c -o $W/botones.o || exit 1
gcc $H ${VARP--DVARIABLES_PRUEBA} -c tools/comun/variables.c -o $W/variables.o || exit 1
gcc $H -DCADENAS_PRUEBA -c tools/comun/cadenas.c -o $W/cadenas.o || exit 1
t0=$(date +%s)
gcc -o $W/fae_h2.exe -Wl,-Map=$W/fae_h2.map -Wl,--large-address-aware $W/h2.o $W/h2_present.o $W/pool.o $W/h2_d3dlog.o $W/h2_asm.o $W/imgload.o $W/h2_files.o $W/virtwin.o $W/sin_steam.o $W/cadenas.o $W/botones.o $W/variables.o \
    $W/dispatch.o $W/h2_imports.o $W/h2_entries.o @$W/objs.txt -ld3d11 -ldxguid -lwinmm 2>&1 | head -30
echo "== enlace $(( $(date +%s) - t0 )) s: $(ls -la $W/fae_h2.exe 2>/dev/null | awk '{print $5}') bytes" | tee -a "$LOG"
