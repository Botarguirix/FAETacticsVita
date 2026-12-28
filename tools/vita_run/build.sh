#!/bin/bash
# Enlaza el juego traducido con el lanzador de la Vita y hace la VPK privada FAETRUN01 (WSL).
# Requisitos: ~/fae/all_c y los .o de tools/build_all.sh (O_DIR, por defecto ~/fae/all_o3), vitasdk.
# Uso (WSL, desde la raiz del repo): bash tools/vita_run/build.sh
# Todo lo que sale (dispatch.c, elf, vpk) deriva del juego: se queda en ~/fae/vita_run, nunca en el repo.
set -eu
REPO=$(cd "$(dirname "$0")/../.." && pwd)
RV=~/fae; C=$RV/all_c; O=${O_DIR:-$RV/all_o3}; W=$RV/vita_run
VS=${VITASDK:-$HOME/vitasdk}; export PATH="$VS/bin:$PATH"
mkdir -p "$W"
[ -f "$RV/vitaGL/libvitaGL.a" ] || { echo "error: falta ~/fae/vitaGL (bash tools/vita_run/vitagl.sh)"; exit 1; }
t0=$(date +%s)
python3 "$REPO/tools/dispatch.py" "$RV/fae.exe" "$RV/funciones.tsv" "$C/externas.txt" "$W/dispatch.c"
CF="-O1 -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard -fno-strict-aliasing -I $REPO/tools -I $C"
arm-vita-eabi-gcc $CF -w -c "$W/dispatch.c" -o "$W/dispatch.o"
arm-vita-eabi-gcc $CF -Wall -c "$REPO/tools/imgload.c" -o "$W/imgload.o"
arm-vita-eabi-gcc $CF -Wall -c "$REPO/tools/vita_run/main.c" -o "$W/main.o"
# capa nativa: tools/vita_run/imports_*.c sustituyen a los stubs debiles de dispatch.c
# Direct3D 11 / DXGI nulo: tablas de tools/vita_run/gen_com.py (en Windows: python tools/vita_run/gen_com.py work/vita_com)
[ -f "$REPO/work/vita_com/com_tables.c" ] || { echo "falta work/vita_com/com_tables.c: ejecutar gen_com.py en Windows"; exit 1; }
arm-vita-eabi-gcc $CF -Wall -I "$REPO/tools/vita_run" -c "$REPO/work/vita_com/com_tables.c" -o "$W/com_tables.o"
arm-vita-eabi-gcc $CF -O2 -w -c "$REPO/tools/third_party/stb_vorbis.c" -o "$W/stb_vorbis.o"
IMPS="$W/com_tables.o $W/stb_vorbis.o"
CF="$CF -O2 -DVC_FUERA"
for f in "$REPO"/tools/vita_run/banco.c "$REPO"/tools/vita_run/com.c "$REPO"/tools/vita_run/pool.c "$REPO"/tools/vita_run/trace.c "$REPO"/tools/vita_run/prof.c "$REPO"/tools/vita_run/gfx.c "$REPO"/tools/vita_run/gfxq.c "$REPO"/tools/vita_run/{port_opts,datos,audio,cerrojos,letras_sys}.c "$REPO"/tools/comun/*.c "$REPO"/tools/vita_run/imports_*.c; do
  b=$(basename "$f" .c); arm-vita-eabi-gcc $CF -Wall -I "$REPO/tools/vita_run" -c "$f" -o "$W/$b.o"; IMPS="$IMPS $W/$b.o"
done
ls "$C"/*.c | sed "s#^$C/#$O/#; s#\.c\$#.o#" > "$W/objs.txt"
n=$(wc -l < "$W/objs.txt"); m=$(xargs ls 2>/dev/null < "$W/objs.txt" | wc -l)
[ "$n" = "$m" ] || { echo "faltan .o: $m de $n (tools/build_all.sh sin terminar?)"; exit 1; }
# guiones aligerados (tools/aligera.py), mirando el tamano (cache de instrucciones de 32 KiB); solo se compila lo que cambia
export AO="-Os -DVC_FUERA"
AL=$RV/alig; python3 "$REPO/tools/aligera.py" "$C" "$REPO/work/gmltable.json" "$REPO/tools/aligerar.txt" "$AL" > "$W/alig.txt"
export AL C REPO
acomp() { [ "$AL/$1.o" -nt "$AL/$1.c" ] && [ "$AL/$1.o" -nt "$REPO/tools/comun/varcache.h" ] && [ "$AL/$1.o" -nt "$REPO/tools/x86rt.h" ] || {
  arm-vita-eabi-gcc $AO -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard -fno-strict-aliasing -w -I "$REPO/tools" -I "$C" -c "$AL/$1.c" -o "$AL/$1.o.tmp" && mv "$AL/$1.o.tmp" "$AL/$1.o"; }; }
export -f acomp
xargs -P 7 -I{} bash -c 'acomp {}' < "$W/alig.txt"
awk -v A="$AL" 'NR==FNR{a[$1]=1;next}{b=$0;sub(/.*\//,"",b);sub(/\.o$/,"",b);print (b in a)?A"/"b".o":$0}' "$W/alig.txt" "$W/objs.txt" > "$W/objs2.txt" && mv "$W/objs2.txt" "$W/objs.txt"
ALIG=$AL bash "$REPO/tools/engine_over.sh" "arm-vita-eabi-gcc $AO -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard -fno-strict-aliasing -w -I $REPO/tools" "$C" "$W/objs.txt" "$W/over" 2aaa040 2ab7420 2b02030 2b25fb0 29b67f0 29b3990 2a2ab10 2a2ab20 2b23800 2978f80 2979f90 2be2bdb 4032e0 29afee0 29732f0 2979200 2993e00 401070 401570 403700 4091c0 409070 2998c70 2997110 2996150 29c1ac0 29980f0 4011d0 29968d0 297a090 297b7d0 29d20b0 29d2240 29d24a0 29d23d0 2c0fade 2bfa5ea 2bef024 2c0366f 2c10040 2ab0490 42b480 4093e0 4033a0 409300 409370 42b3e0 403410 29b57a0 2998db0 29c1a40 29c1cc0 253d440 2507c30 27b9650 265ad40 2695610 2652940 2ab5e60 2a86e80 2ab6eb0 2bdf6e0 2be0030 287d8a0 2775ed0 29c3200 2abd880
# lo que corre en cada paso, junto y al lado de la capa nativa: guiones aligerados y funciones sustituidas, luego el motor (t*.o) y al
# final el resto. Con 78 MB de codigo, en el orden de siempre muchas de esas llamadas daban un salto intermedio y caian en paginas lejanas
awk -v A="$AL/" -v V="$W/over/" '{b=$0;sub(/.*\//,"",b);c=index($0,A)==1||index($0,V)==1?0:b~/^t/?1:2;print c"\t"NR"\t"$0}' "$W/objs.txt" | sort -n -k1,1 -k2,2 | cut -f3 > "$W/objs2.txt"
[ "$(wc -l < "$W/objs2.txt")" = "$(wc -l < "$W/objs.txt")" ] && mv "$W/objs2.txt" "$W/objs.txt"
# MEMDBG=1: VPK para buscar fugas de memoria (memdbg.c)
WRAP=
if [ -n "${MEMDBG:-}" ]; then
  arm-vita-eabi-gcc $CF -Wall -c "$REPO/tools/vita_run/memdbg.c" -o "$W/memdbg.o"; IMPS="$IMPS $W/memdbg.o"
  WRAP=,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=memalign,--wrap=free
fi
enlaza() {
arm-vita-eabi-gcc -L"$RV/vitaGL" -Wl,-q,--wrap=sceGxmBeginScene,--wrap=sceGxmCreateRenderTarget$WRAP -o "$W/fae_run.elf" "$W/main.o" $HUECO $IMPS "$W/imgload.o" "$W/dispatch.o" @"$W/objs.txt" \
    -lvitaGL -lz -lSceAudio_stub -lvitashark -lSceShaccCgExt -lmathneon -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub \
    -lSceGxm_stub -lSceDisplay_stub -lSceCommonDialog_stub -lSceAppMgr_stub -lSceSysmodule_stub -lSceCtrl_stub -lSceTouch_stub -lScePower_stub -lScePvf_stub \
    -lSceLibKernel_stub -lSceKernelThreadMgr_stub -lSceSysmem_stub -lSceIofilemgr_stub -lstdc++ -lm 2>&1 | grep -v "^$" | head -20
}
# vita-elf-create aborta cuando el codigo acaba justo antes de una pagina y no le cabe su tabla: se enlaza otra vez con un hueco
for h in 0 8192 16384 24576; do
  HUECO=; [ $h = 0 ] || { echo "const char vr_hueco[$h] __attribute__((used, section(\".text.hueco\"))) = {1};" > "$W/hueco.c"; arm-vita-eabi-gcc -c "$W/hueco.c" -o "$W/hueco.o" -w; HUECO="$W/hueco.o"; echo "== hueco de $h"; }
  enlaza; rm -f "$W/fae_run.velf"; vita-elf-create "$W/fae_run.elf" "$W/fae_run.velf" > "$W/velf.log" && break
done
[ -f "$W/fae_run.velf" ] || exit 1
arm-vita-eabi-size "$W/fae_run.elf" | tail -1
vita-make-fself -c -a 0x2808000000000000 "$W/fae_run.velf" "$W/eboot.bin"
vita-mksfoex -s APP_VER=${APP_VER:-01.01} -s TITLE_ID=FAETRUN01 -d ATTRIBUTE2=12 "Fae Tactics" "$W/param.sfo"
LA=(); L="$REPO/work/livearea"  # imagenes del usuario (livearea.py); sin ellas, las de vitasdk
[ -f "$L/template.xml" ] && LA=(-a "$L/icon0.png=sce_sys/icon0.png" -a "$L/pic0.png=sce_sys/pic0.png" -a "$L/bg.png=sce_sys/livearea/contents/bg.png"     -a "$L/startup.png=sce_sys/livearea/contents/startup.png" -a "$L/template.xml=sce_sys/livearea/contents/template.xml")
for t in "$REPO"/fuentes/*.ttf; do LA+=(-a "$t=fuentes/$(basename "$t")"); done; LA+=(-a "$REPO/fuentes/LICENCIAS.txt=fuentes/LICENCIAS.txt")  # letras de MODS
vita-pack-vpk -s "$W/param.sfo" -b "$W/eboot.bin" "${LA[@]}" "$W/FaeTacticsVita.vpk"
echo "== vpk $(du -h "$W/FaeTacticsVita.vpk" | cut -f1) en $(( $(date +%s) - t0 )) s: $W/FaeTacticsVita.vpk"
echo "   en la Vita: copiar los 5 archivos de Steam a ux0:data/faetactics/; el registro sale en run.txt"
