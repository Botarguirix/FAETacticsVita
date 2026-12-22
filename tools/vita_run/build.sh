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
for f in "$REPO"/tools/vita_run/com.c "$REPO"/tools/vita_run/pool.c "$REPO"/tools/vita_run/trace.c "$REPO"/tools/vita_run/prof.c "$REPO"/tools/vita_run/gfx.c "$REPO"/tools/vita_run/gfxq.c "$REPO"/tools/vita_run/{port_opts,datos,audio,cerrojos,letras_sys}.c "$REPO"/tools/comun/*.c "$REPO"/tools/vita_run/imports_*.c; do
  b=$(basename "$f" .c); arm-vita-eabi-gcc $CF -Wall -I "$REPO/tools/vita_run" -c "$f" -o "$W/$b.o"; IMPS="$IMPS $W/$b.o"
done
ls "$C"/*.c | sed "s#^$C/#$O/#; s#\.c\$#.o#" > "$W/objs.txt"
n=$(wc -l < "$W/objs.txt"); m=$(xargs ls 2>/dev/null < "$W/objs.txt" | wc -l)
[ "$n" = "$m" ] || { echo "faltan .o: $m de $n (tools/build_all.sh sin terminar?)"; exit 1; }
bash "$REPO/tools/calientes.sh"
bash "$REPO/tools/engine_over.sh" "arm-vita-eabi-gcc -O2 -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard -fno-strict-aliasing -w -I $REPO/tools" "$C" "$W/objs.txt" "$W/over" 2aaa040 2ab7420 2b02030 2b25fb0 29b67f0 29b3990 2a2ab10 2a2ab20 2b23800 2978f80 2979f90 2be2bdb
arm-vita-eabi-gcc -L"$RV/vitaGL" -Wl,-q,--wrap=sceGxmBeginScene,--wrap=sceGxmCreateRenderTarget -o "$W/fae_run.elf" "$W/main.o" $IMPS "$W/imgload.o" "$W/dispatch.o" @"$W/objs.txt" \
    -lvitaGL -lz -lSceAudio_stub -lvitashark -lSceShaccCgExt -lmathneon -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub \
    -lSceGxm_stub -lSceDisplay_stub -lSceCommonDialog_stub -lSceAppMgr_stub -lSceSysmodule_stub -lSceCtrl_stub -lSceTouch_stub -lScePower_stub -lScePvf_stub \
    -lSceLibKernel_stub -lSceKernelThreadMgr_stub -lSceSysmem_stub -lSceIofilemgr_stub -lstdc++ -lm 2>&1 | grep -v "^$" | head -20
arm-vita-eabi-size "$W/fae_run.elf" | tail -1
vita-elf-create "$W/fae_run.elf" "$W/fae_run.velf" > "$W/velf.log"
vita-make-fself -c -a 0x2808000000000000 "$W/fae_run.velf" "$W/eboot.bin"
vita-mksfoex -s APP_VER=${APP_VER:-01.01} -s TITLE_ID=FAETRUN01 -d ATTRIBUTE2=12 "Fae Tactics" "$W/param.sfo"
LA=(); L="$REPO/work/livearea"  # imagenes del usuario (livearea.py); sin ellas, las de vitasdk
[ -f "$L/template.xml" ] && LA=(-a "$L/icon0.png=sce_sys/icon0.png" -a "$L/pic0.png=sce_sys/pic0.png" -a "$L/bg.png=sce_sys/livearea/contents/bg.png"     -a "$L/startup.png=sce_sys/livearea/contents/startup.png" -a "$L/template.xml=sce_sys/livearea/contents/template.xml")
for t in "$REPO"/fuentes/*.ttf; do LA+=(-a "$t=fuentes/$(basename "$t")"); done; LA+=(-a "$REPO/fuentes/LICENCIAS.txt=fuentes/LICENCIAS.txt")  # letras de MODS
vita-pack-vpk -s "$W/param.sfo" -b "$W/eboot.bin" "${LA[@]}" "$W/FaeTacticsVita.vpk"
echo "== vpk $(du -h "$W/FaeTacticsVita.vpk" | cut -f1) en $(( $(date +%s) - t0 )) s: $W/FaeTacticsVita.vpk"
echo "   en la Vita: copiar los 5 archivos de Steam a ux0:data/faetactics/; el registro sale en run.txt"
