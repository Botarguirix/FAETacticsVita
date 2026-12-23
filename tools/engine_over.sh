#!/bin/bash
# Deja que la capa nativa sustituya funciones del juego ya traducidas: en una COPIA del .c que define cada f_XXXX se llama
# orig_XXXX a la definicion y se recompila (los objetos originales no se tocan). No vale con renombrar el simbolo en el .o:
# las llamadas desde el mismo archivo seguirian yendo a la original.
# Uso: engine_over.sh "<gcc con sus opciones>" <carpeta de .c> <lista de .o> <salida> funciones...
set -eu
CC=$1; C=$2; L=$3; OUT=$4; shift 4; mkdir -p "$OUT"; [ "$(cat "$OUT/op.txt" 2>/dev/null)" = "$CC" ] || rm -f "$OUT"/*.o; rm -rf "$OUT/ant"; mkdir "$OUT/ant"; mv "$OUT"/*.c "$OUT"/*.o "$OUT/ant/" 2>/dev/null || true; echo "$CC" > "$OUT/op.txt"
IDX=$(grep -E "^uint64_t f_($(IFS='|'; echo "$*"))\(uint32_t esp.*\{" "$C"/*.c | sed -E 's/^(.*\.c):uint64_t f_([0-9a-f]+)\(.*/\2 \1/')  # una sola pasada por todo el codigo
for a in "$@"; do
  c=$(awk -v a="$a" '$1==a{print $2; exit}' <<< "$IDX"); [ -n "$c" ] || { echo "error: no encuentro f_$a"; exit 1; }
  b=$(basename "$c"); [ -e "$OUT/$b" ] || { [ -n "${ALIG:-}" ] && [ -e "$ALIG/$b" ] && c=$ALIG/$b; cp "$c" "$OUT/$b"; }  # ALIG: carpeta de guiones aligerados
  sed -i -E "s/^uint64_t f_$a(\(uint32_t esp.*\{)/uint64_t orig_$a\1/" "$OUT/$b"
done
for c in "$OUT"/*.c; do b=$(basename "$c" .c); grep -q "/$b\.o\$" "$L"
  if [ -e "$OUT/ant/$b.o" ] && cmp -s "$c" "$OUT/ant/$b.c" && [ "$OUT/ant/$b.o" -nt "$(dirname "$0")/x86rt.h" ] && [ "$OUT/ant/$b.o" -nt "$(dirname "$0")/comun/varcache.h" ]; then mv "$OUT/ant/$b.o" "$OUT/$b.o"; continue; fi  # igual que la otra vez
  $CC -I "$C" -c "$c" -o "$OUT/$b.o" & done
for j in $(jobs -p); do wait "$j"; done
for c in "$OUT"/*.c; do b=$(basename "$c" .c); sed -i "s#^.*/$b\.o\$#$OUT/$b.o#" "$L"; done
rm -rf "$OUT/ant"; echo "funciones del motor sustituidas: $# en $(ls "$OUT"/*.o | wc -l) objetos"
