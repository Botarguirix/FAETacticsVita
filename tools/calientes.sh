#!/bin/bash
# Recompila con -O2 los objetos de tools/calientes.txt (WSL, desde la raiz del repo; lo llama tools/vita_run/build.sh).
set -eu
REPO=$(cd "$(dirname "$0")/.." && pwd); RV=~/fae; C=$RV/all_c; O=${O_DIR:-$RV/all_o3}
export PATH="${VITASDK:-$HOME/vitasdk}/bin:$PATH"
CF="-O2 -mcpu=cortex-a9 -mthumb -mfpu=neon -mfloat-abi=hard -fno-strict-aliasing -w -I $REPO/tools -I $C"
files=$(python3 - "$REPO" <<'P'
import json, sys
t = json.load(open(sys.argv[1] + "/work/gmltable.json"))
for l in open(sys.argv[1] + "/tools/calientes.txt"):
    l = l.strip()
    if not l or l[0] == "#": continue
    if l.startswith("gml_"):
        if l in t: v = t[l]; print("%x" % (v if isinstance(v, int) else int(str(v), 16)))
        else: print("no esta", l, file=sys.stderr)
    else: print(l)
P
)
todo=""
for a in $files; do
  c=$(grep -lE "^uint64_t f_$a\(uint32_t esp.*\{" "$C"/*.c | head -1); [ -n "$c" ] || { echo "no encuentro f_$a"; continue; }
  case " $todo " in *" $c "*) ;; *) todo="$todo $c";; esac
done
n=0
for c in $todo; do
  b=$(basename "$c" .c); [ -f "$O/$b.o2" ] && [ "$O/$b.o2" -nt "$c" ] && [ ! "$O/$b.o" -nt "$O/$b.o2" ] && continue
  (arm-vita-eabi-gcc $CF -c "$c" -o "$O/$b.o" && touch "$O/$b.o2") & n=$((n+1))
  while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done
done
wait
echo "== calientes: $(echo $todo | wc -w) archivos con -O2, $n recompilados"
